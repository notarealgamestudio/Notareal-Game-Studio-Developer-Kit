/* nrpresets.js - the studio-wide style system: in-depth art, sprite and gameplay presets that any engine can read.
 *
 *   NRPresets.ART      art styles (palette + dither / glow / outline / saturation / grain / scanlines)
 *   NRPresets.SPRITES  sprite looks (pixel size, outline, shadow, animation speed, head size, palette)
 *   NRPresets.PLAY     gameplay packs (speed, difficulty, lives, enemies, camera, laps, items, gravity, rubber band)
 *   NRPresets.PACKS    ready-made combinations ("make the game completely different" in one click)
 *
 *   NRPresets.ensure(P)            creates P.presetStyle without touching P.style (that is the sprite-sheet style string)
 *   NRPresets.apply(P, packId)     applies a whole pack to the project and to the active arcade cfg / 3D level
 *   NRPresets.applyArt / applySprites / applyPlay
 *   NRPresets.theme(P)             the resolved palette, with [r,g,b] colours the engines draw
 *   NRPresets.set(P, kind, key, v) fine-grained control used by the Style lab
 *   NRPresets.reset(P)
 *
 * Pure data + plain objects: browser and Node safe, no DOM.
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require !== 'undefined';
    const N = {};
    const clone = o => JSON.parse(JSON.stringify(o));
    const clamp = (v, a, b) => v < a ? a : v > b ? b : v;

    const P = (sky, sky2, ground, road, kerb, wall, accent, accent2, ink, ui) => ({ sky, sky2, ground, road, kerb, wall, accent, accent2, ink, ui });

    N.ART = [
        { id: 'handheld', name: '16-bit handheld', about: 'Bright primaries, chunky dithering and a tiny palette: the look of a late handheld cartridge.',
          palette: P([104, 176, 232], [216, 240, 255], [88, 160, 80], [96, 96, 104], [232, 216, 120], [120, 112, 128], [255, 210, 74], [90, 230, 140], [24, 24, 32], [248, 248, 248]),
          look: { dither: 1, glow: 0, outline: 1, saturation: .9, contrast: 1.1, grain: 0, scanlines: 0 } },
        { id: 'arcade', name: 'Arcade CRT', about: 'Saturated coin-op colours, soft glow and faint scanlines.',
          palette: P([40, 24, 90], [220, 80, 160], [40, 120, 90], [70, 70, 86], [255, 220, 70], [90, 70, 140], [255, 80, 160], [80, 240, 255], [10, 8, 20], [255, 255, 255]),
          look: { dither: 0, glow: 1, outline: 0, saturation: 1.25, contrast: 1.15, grain: .1, scanlines: 1 } },
        { id: 'cartoon', name: 'Saturday cartoon', about: 'Bold ink outlines, flat bright fills and no subtlety whatsoever.',
          palette: P([120, 200, 255], [255, 244, 200], [110, 200, 90], [110, 110, 120], [255, 210, 60], [140, 90, 160], [255, 90, 60], [60, 220, 200], [30, 20, 20], [255, 255, 240]),
          look: { dither: 0, glow: 0, outline: 1, saturation: 1.2, contrast: 1.05, grain: 0, scanlines: 0 } },
        { id: 'roadtrip', name: "Sunset highway", about: 'Golden-hour coastal highway: orange sky, purple mountains, warm tarmac.',
          palette: P([255, 146, 64], [86, 58, 128], [196, 152, 92], [82, 78, 88], [244, 214, 120], [124, 84, 64], [255, 170, 60], [255, 220, 120], [28, 18, 20], [255, 244, 226]),
          look: { dither: 0, glow: .35, outline: 0, saturation: 1.15, contrast: 1.05, grain: .05, scanlines: 0 } },
        { id: 'neon', name: 'Neon frontier', about: 'Jungle midnight with neon signage: deep teal, hot pink and electric lime.',
          palette: P([10, 28, 46], [16, 90, 96], [20, 60, 44], [44, 46, 62], [80, 255, 170], [26, 70, 82], [255, 60, 190], [90, 255, 210], [6, 10, 14], [240, 255, 252]),
          look: { dither: 0, glow: 1, outline: 0, saturation: 1.35, contrast: 1.2, grain: .06, scanlines: 1 } },
        { id: 'world', name: 'Travel poster', about: 'Sun-bleached postcard colours: clean skies, warm stone, painted signs.',
          palette: P([86, 170, 214], [238, 228, 198], [190, 174, 120], [120, 110, 96], [240, 226, 170], [170, 116, 92], [232, 96, 70], [70, 180, 170], [36, 30, 24], [255, 252, 240]),
          look: { dither: .4, glow: 0, outline: 0, saturation: .95, contrast: .98, grain: .08, scanlines: 0 } },
        { id: 'noir', name: 'Noir', about: 'Black, white and one hot accent. Streetlights do all the work.',
          palette: P([18, 20, 28], [92, 98, 116], [52, 56, 64], [30, 32, 40], [214, 214, 220], [26, 28, 36], [255, 60, 50], [220, 220, 230], [8, 8, 10], [245, 245, 250]),
          look: { dither: .6, glow: .2, outline: 1, saturation: 0, contrast: 1.35, grain: .18, scanlines: 0 } },
        { id: 'pastel', name: 'Cozy pastel', about: 'Soft pinks, mints and cream: gentle on the eyes, friendly on the screen.',
          palette: P([196, 222, 245], [255, 238, 236], [176, 222, 186], [214, 208, 220], [255, 228, 186], [198, 178, 210], [255, 150, 178], [150, 220, 204], [70, 62, 72], [255, 250, 250]),
          look: { dither: 0, glow: .15, outline: 0, saturation: .8, contrast: .9, grain: 0, scanlines: 0 } },
        { id: 'night', name: 'Neon city night', about: 'Rain-slick streets, blue shadows and hot magenta light.',
          palette: P([8, 12, 30], [42, 20, 74], [30, 36, 48], [34, 36, 48], [255, 190, 60], [20, 24, 38], [80, 220, 255], [255, 70, 180], [6, 6, 12], [236, 246, 255]),
          look: { dither: 0, glow: 1, outline: 0, saturation: 1.3, contrast: 1.2, grain: .05, scanlines: 1 } },
        { id: 'paper', name: 'Paper diorama', about: 'Limited earthy inks, hard shadows and folded-paper edges.',
          palette: P([186, 214, 214], [244, 238, 220], [176, 190, 140], [150, 138, 116], [234, 204, 140], [154, 126, 94], [206, 96, 72], [110, 160, 120], [44, 38, 30], [252, 248, 236]),
          look: { dither: .5, glow: 0, outline: 1, saturation: .8, contrast: 1.05, grain: .12, scanlines: 0 } }
    ];

    N.SPRITES = [
        { id: 'chunky', name: 'Chunky pixels', about: 'Big readable pixels and a one-pixel ink outline: handheld heroes and enemies.',
          look: { pixel: 3, outline: 1, shadow: 1, anim: 1, head: 1, squash: 1, dither: .4, saturation: 1 } },
        { id: 'clean', name: 'Clean modern', about: 'Smaller pixels, smooth outlines, soft contact shadows.',
          look: { pixel: 2, outline: 0, shadow: 1, anim: 1.15, head: 1, squash: .8, dither: 0, saturation: 1.05 } },
        { id: 'bold', name: 'Bold ink', about: 'Thick black outline and flat colour: sprites that read across a room.',
          look: { pixel: 3, outline: 2, shadow: 0, anim: 1, head: 1, squash: 1.1, dither: 0, saturation: 1.2 } },
        { id: 'tall', name: 'Tall & lanky', about: 'Long limbs, small heads, exaggerated strides.',
          look: { pixel: 2, outline: 1, shadow: 1, anim: 1.1, head: .82, squash: .9, dither: 0, saturation: 1 } },
        { id: 'chibi', name: 'Super-deformed', about: 'Big heads, tiny bodies, bouncy animation: mascot energy.',
          look: { pixel: 3, outline: 1, shadow: 1, anim: 1.25, head: 1.35, squash: 1.25, dither: .2, saturation: 1.15 } },
        { id: 'real', name: 'Realistic proportions', about: 'Seven-and-a-half heads tall, subtle shading, restrained motion.',
          look: { pixel: 1, outline: 0, shadow: 1, anim: .9, head: .9, squash: .6, dither: 0, saturation: .9 } },
        { id: 'shadowless', name: 'Flat & shadowless', about: 'No outline, no shadow: pure silhouette and colour.',
          look: { pixel: 2, outline: 0, shadow: 0, anim: 1, head: 1, squash: .9, dither: .3, saturation: 1.1 } },
        { id: 'noir', name: 'Ink blot', about: 'High-contrast black and white sprites with a single accent colour.',
          look: { pixel: 3, outline: 2, shadow: 1, anim: 1, head: 1, squash: .9, dither: .7, saturation: 0 } }
    ];

    N.PLAY = [
        { id: 'classic', name: 'Classic', about: 'The numbers each engine shipped with.',
          rules: { speed: 1, difficulty: 1, lives: 3, enemies: 1, camera: 'chase', laps: 3, items: 1, gravity: 1, rubber: .5 } },
        { id: 'relaxed', name: 'Relaxed', about: 'Slower, fewer enemies, more lives: a gentle tour of your game.',
          rules: { speed: .8, difficulty: .6, lives: 5, enemies: .6, camera: 'chase', laps: 2, items: 1, gravity: .9, rubber: .8 } },
        { id: 'normal', name: 'Normal', about: 'A fair fight: the default balance.',
          rules: { speed: 1, difficulty: 1, lives: 3, enemies: 1, camera: 'chase', laps: 3, items: 1, gravity: 1, rubber: .5 } },
        { id: 'hard', name: 'Hard', about: 'Faster, tougher, fewer lives. The AI stops being polite.',
          rules: { speed: 1.2, difficulty: 1.4, lives: 2, enemies: 1.4, camera: 'chase', laps: 4, items: 1, gravity: 1.05, rubber: .25 } },
        { id: 'turbo', name: 'Turbo everything', about: 'Everything is faster: movement, enemies, projectiles, the lot.',
          rules: { speed: 1.5, difficulty: 1.2, lives: 3, enemies: 1.2, camera: 'chase', laps: 3, items: 1, gravity: 1.1, rubber: .6 } },
        { id: 'kart', name: 'Kart party', about: 'Three laps, items on, rivals that rubber-band just enough.',
          rules: { speed: 1, difficulty: 1, lives: 3, enemies: 1, camera: 'chase', laps: 3, items: 1, gravity: 1, rubber: .75 } },
        { id: 'roadtrip', name: "Road trip", about: 'Long fast laps, light traffic, checkpoint pressure.',
          rules: { speed: 1.15, difficulty: .9, lives: 3, enemies: .8, camera: 'hood', laps: 4, items: 0, gravity: 1, rubber: .35 } },
        { id: 'cinematic', name: 'Cinematic', about: 'First-person or low camera, slower pace, fewer HUD distractions.',
          rules: { speed: .95, difficulty: .9, lives: 4, enemies: .9, camera: 'hood', laps: 3, items: 0, gravity: 1, rubber: .4 } }
    ];

    const find = (list, id) => list.find(x => x.id === id) || list[0];
    N.art = id => find(N.ART, id);
    N.sprite = id => find(N.SPRITES, id);
    N.play = id => find(N.PLAY, id);

    N.PACKS = [
        { id: 'sunset', name: 'Sunset Cruiser', about: "Golden sky, chunky sprites, fast laps and a hood camera.",
          art: 'roadtrip', sprite: 'chunky', play: 'roadtrip', palette: { accent: [255, 170, 60] } },
        { id: 'neon', name: 'Neon Frontier', about: 'Jungle midnight, neon signage, loose drift handling and a first-person bumper view.',
          art: 'neon', sprite: 'bold', play: 'kart', palette: { accent: [255, 60, 190] } },
        { id: 'kart', name: 'Saturday Kart', about: 'Cartoon outlines, chibi mascots, three laps and items everywhere.',
          art: 'cartoon', sprite: 'chibi', play: 'kart' },
        { id: 'handheld', name: 'Handheld Hero', about: 'A whole game that looks like it shipped on a 16-bit cartridge.',
          art: 'handheld', sprite: 'chunky', play: 'normal' },
        { id: 'noir', name: 'Noir City', about: 'Monochrome art, ink-blot sprites, a hard difficulty and one red accent.',
          art: 'noir', sprite: 'noir', play: 'hard' },
        { id: 'pastel', name: 'Cozy Pastel', about: 'Soft colours, clean sprites and a relaxed pace for a calm evening game.',
          art: 'pastel', sprite: 'clean', play: 'relaxed' },
        { id: 'arcade', name: 'Coin-op Arcade', about: 'CRT glow, bold sprites and turbo speed. Insert coin.',
          art: 'arcade', sprite: 'bold', play: 'turbo' },
        { id: 'world', name: 'World Tour', about: 'Travel-poster colours, realistic proportions and long scenic laps.',
          art: 'world', sprite: 'real', play: 'roadtrip' },
        { id: 'night', name: 'Midnight Run', about: 'Neon city, clean sprites, hard rivals and a low camera.',
          art: 'night', sprite: 'clean', play: 'hard', palette: { accent: [80, 220, 255] } },
        { id: 'paper', name: 'Paper Diorama', about: 'Folded-paper art, ink outlines and a gentle storybook pace.',
          art: 'paper', sprite: 'bold', play: 'relaxed' }
    ];
    N.packs = () => N.PACKS;
    N.pack = id => find(N.PACKS, id);

    const blank = () => ({
        pack: '', art: 'arcade', sprite: 'clean', play: 'normal',
        palette: {}, artLook: {}, spriteLook: {}, rules: {},
        custom: { art: false, sprite: false, play: false }
    });
    N.ensure = project => {
        if (!project) return blank();
        const S = project.presetStyle = Object.assign(blank(), project.presetStyle || {});
        S.palette = S.palette || {}; S.artLook = S.artLook || {}; S.spriteLook = S.spriteLook || {}; S.rules = S.rules || {};
        return S;
    };
    N.artLook = project => {
        const S = N.ensure(project);
        return Object.assign({ grade: 1 }, N.art(S.art).look, S.artLook || {});
    };
    N.theme = project => {
        const S = N.ensure(project);
        return Object.assign({}, N.art(S.art).palette, S.palette || {});
    };
    N.spriteLook = project => {
        const S = N.ensure(project);
        return Object.assign({}, N.sprite(S.sprite).look, S.spriteLook || {});
    };
    N.rules = project => {
        const S = N.ensure(project);
        return Object.assign({}, N.play(S.play).rules, S.rules || {});
    };
    const hex = c => '#' + (c || [0, 0, 0]).slice(0, 3).map(v => clamp(v | 0, 0, 255).toString(16).padStart(2, '0')).join('');
    N.hex = hex;
    N.rgb = h => { const s = String(h || '#000000').replace('#', ''); return [0, 2, 4].map(i => parseInt(s.slice(i, i + 2), 16) || 0); };

    /* write the style into the places the engines actually read */
    N.sync = project => {
        if (!project) return null;
        const S = N.ensure(project), theme = N.theme(project), rules = N.rules(project), look = N.spriteLook(project), artLook = N.artLook(project);
        project.presetStyle = S;
        const cfg = project.arcade && project.arcade.cfg;
        if (cfg) {
            cfg.theme = theme; cfg.artStyle = S.art; cfg.spriteStyle = S.sprite; cfg.gameplay = S.play;
            cfg.color = hex(theme.accent); cfg.color2 = hex(theme.accent2);
            cfg.spriteLook = look; cfg.artLook = artLook; cfg.rules = rules;
            if (rules.laps) cfg.laps = rules.laps;
            cfg.difficulty = rules.difficulty;
            if (rules.camera) cfg.camera = rules.camera;
        }
        if (project.level3d && project.level3d.objs && project.level3d.objs.length) {
            /* only recolour a level the style system owns, never a hand-painted one twice */
            if (project.level3d.skyStyle !== S.art) {
                project.level3d.sky = [theme.sky, theme.sky2];
                project.level3d.ground = theme.ground;
                project.level3d.skyStyle = S.art;
            }
        }
        return S;
    };

    N.applyArt = (project, id) => { const S = N.ensure(project); S.art = N.art(id).id; S.palette = {}; S.artLook = {}; S.pack = ''; N.sync(project); return S.art; };
    N.applySprites = (project, id) => { const S = N.ensure(project); S.sprite = N.sprite(id).id; S.spriteLook = {}; S.pack = ''; N.sync(project); return S.sprite; };
    N.applyPlay = (project, id) => { const S = N.ensure(project); S.play = N.play(id).id; S.rules = {}; S.pack = ''; N.sync(project); return S.play; };

    N.apply = (project, packId) => {
        const S = N.ensure(project), p = N.pack(packId);
        S.pack = p.id; S.art = p.art; S.sprite = p.sprite; S.play = p.play;
        S.palette = Object.assign({}, p.palette || {});
        S.artLook = {}; S.spriteLook = {}; S.rules = {};
        S.custom = { art: false, sprite: false, play: false };
        N.sync(project);
        return S;
    };
    N.reset = project => {
        const S = N.ensure(project);
        Object.assign(S, blank());
        N.sync(project);
        return S;
    };
    N.set = (project, kind, key, value) => {
        const S = N.ensure(project);
        if (kind === 'palette') { S.palette[key] = Array.isArray(value) ? value : N.rgb(value); S.custom.art = true; S.pack = ''; }
        else if (kind === 'artLook') { S.artLook[key] = value; S.custom.art = true; S.pack = ''; }
        else if (kind === 'sprite') { S.spriteLook[key] = value; S.custom.sprite = true; S.pack = ''; }
        else if (kind === 'rules') { S.rules[key] = value; S.custom.play = true; S.pack = ''; }
        else if (kind === 'art') S.art = N.art(value).id;
        else if (kind === 'sprites') S.sprite = N.sprite(value).id;
        else if (kind === 'play') S.play = N.play(value).id;
        N.sync(project);
        return S;
    };
    N.summary = project => {
        const S = N.ensure(project);
        return { pack: S.pack ? N.pack(S.pack).name : 'Custom mix', art: N.art(S.art).name, sprite: N.sprite(S.sprite).name, play: N.play(S.play).name, rules: N.rules(project) };
    };
    N.describe = project => JSON.stringify({ art: N.ensure(project).art, sprite: N.ensure(project).sprite, play: N.ensure(project).play, palette: N.theme(project), artLook: N.artLook(project), spriteLook: N.spriteLook(project), rules: N.rules(project) }, null, 2);

    if (isNode) module.exports = N; else root.NRPresets = N;
})(typeof window !== 'undefined' ? window : globalThis);
