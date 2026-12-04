/* nr3d_sandbox.js (v1.13) - open-world 3D movement sandbox ("Sunlit Isles"): the classic 3D platformer style of play - a hub island with a mountain, a
 * wall-kick tower, a lava-pit platform course, goombas-style walkers, a stompable boss, coins, red coins and stars - built on the offline
 * software 3D renderer (nr3d.js) and the posable human + preset animations (nranim.js).
 * MOVEMENT (numbers come from the ROM catalog data where a real game gave them, tuned for metres/seconds):
 *   - speed ramps to a target each frame and jump height grows with run speed (16-bit platformer: 0x50 standing -> 0x61 at full speed);
 *   - variable jump gravity: light while Z is held, double when released (SMW 3 vs 6 per frame) so taps hop and holds soar;
 *   - the heading steers toward the input in limited turn windows (top-down action-adventure angle steering) with a skid + side-flip turn-around at speed;
 *   - hits knock back for a short timer and grant invincibility frames (top-down action-adventure knockback / flashing);
 *   - jump chain (single -> double -> triple inside a landing window), long jump, backflip, side flip, wall slide + wall kick, dive + belly slide,
 *     ground pound, punch, crouch, ledge grab.
 * Keys: Arrows move relative to the camera (auto-chase), Z jump, X punch / dive (in air), C crouch (on ground) / ground pound (in air).
 * g = A.create('sandbox3d', cfg, {seed}); g.step(keys); g.draw(ctx); g.s = state. */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require !== 'undefined';
    const A = isNode ? require('./nrarcade.js') : root.NRArcade, N3 = isNode ? require('./nr3d.js') : root.NR3D, An = isNode ? require('./nranim.js') : root.NRAnim, F = isNode ? require('./nrfacade.js') : root.NRFacade, Cl = isNode ? require('./nrcloth.js') : root.NRCloth, Sp = isNode ? require('./nrsprite3d.js') : root.NRSprite3D;
    const DR = isNode ? (function () { try { return require('./nrdrive.js'); } catch (e) { return null; } })() : root.NRDrive;
    const W = A.W, H = A.H, clamp = (v, a, b) => v < a ? a : v > b ? b : v, lerp = (a, b, t) => a + (b - a) * t, rng = seed => { let s = (seed >>> 0) || 1; return () => (s = (s * 1664525 + 1013904223) >>> 0) / 4294967296; };
    const angDiff = (a, b) => { let d = b - a; while (d > Math.PI) d -= 2 * Math.PI; while (d < -Math.PI) d += 2 * Math.PI; return d; };
    const SB = {};
    /* ---- enemy roster: six kinds of enemy, each a different fight ---- */
    SB.ENEMIES = [
        { id: 'walker', name: 'Walker', about: 'Patrols a patch and chases what it sees. Stomp it, punch it or ground pound it.', body: [150, 95, 55], feet: [240, 210, 170], speed: 1.6, chase: 3.4, scale: 1, stomp: true, punch: true },
        { id: 'hopper', name: 'Hopper', about: 'Hops at you in arcs; easy to stomp between hops.', body: [96, 176, 88], feet: [250, 240, 190], speed: 1.3, chase: 2.6, scale: .85, stomp: true, punch: true, hop: true },
        { id: 'flyer', name: 'Flyer', about: 'Hovers and bobs at head height. Stomping it hurts you: punch, dive or ground pound it.', body: [86, 128, 224], feet: [210, 226, 255], speed: 2, chase: 3.8, scale: .9, stomp: false, punch: true, air: true },
        { id: 'charger', name: 'Charger', about: 'Winds up, then dashes in a straight line. Side-step it and stomp it while it is dazed.', body: [206, 92, 62], feet: [255, 220, 120], speed: 1.2, chase: 2.4, scale: 1.1, stomp: true, punch: true, dash: true },
        { id: 'shooter', name: 'Spitter', about: 'Keeps its distance and spits slow shots. Close in, then stomp or punch it.', body: [156, 88, 188], feet: [230, 210, 250], speed: 1.4, chase: 2.2, scale: .95, stomp: true, punch: true, shoot: true },
        { id: 'spiky', name: 'Spiker', about: 'A spiked shell: stomping it hurts you. Punch it, dive on it or ground pound it.', body: [122, 124, 136], feet: [70, 72, 80], speed: 1.4, chase: 3, scale: 1, stomp: false, punch: true, spikes: true }
    ];
    SB.ENEMY_IDS = SB.ENEMIES.map(e => e.id);
    SB.enemyInfo = id => SB.ENEMIES.find(e => e.id === id) || SB.ENEMIES[0];
    /* ---- people: preset looks and jobs. Each look is built from the same 3D character rig the hero uses, with a
     * sex that changes the silhouette (wider hips and shoulders narrower for women, the opposite for men) and an
     * optional skirt. The 3D level builder's Person tool places one and lets you change its name, sex, look, job and
     * the line it says when you walk up to it. ---- */
    SB.ROLES = [
        { id: 'wander', name: 'Wander around', about: 'Walks a small patch and stops to talk when you come close.' },
        { id: 'stand', name: 'Stand and talk', about: 'Stays where it is placed and greets you.' },
        { id: 'guard', name: 'Guard', about: 'Paces a short beat and warns you when you get close.' },
        { id: 'shop', name: 'Shopkeeper', about: 'Stays behind a counter and greets customers.' }
    ];
    SB.roleInfo = id => SB.ROLES.find(r => r.id === id) || SB.ROLES[0];
    SB.CAST = [
        { id: 'man_blue', name: 'Man · blue shirt', sex: 'm', role: 'wander', line: 'Nice day for it.', style: { sex: 'm', skin: [196, 140, 100], hair: [34, 24, 18], hairStyle: 'short', shirt: [60, 110, 190], pants: [50, 60, 80], shoes: [40, 34, 30], height: 1.02, bulk: 1.1, eye: [60, 44, 30] } },
        { id: 'man_worker', name: 'Man · work jacket', sex: 'm', role: 'wander', line: 'Mind the crates.', style: { sex: 'm', skin: [150, 98, 66], hair: [30, 24, 20], hairStyle: 'crewcut', shirt: [200, 150, 60], pants: [90, 84, 70], shoes: [52, 44, 36], jacket: [120, 96, 60], beanie: [200, 90, 40], stubble: true, height: 1.04, bulk: 1.16, eye: [50, 36, 26] } },
        { id: 'man_guard', name: 'Man · guard', sex: 'm', role: 'guard', line: 'Move along, please.', style: { sex: 'm', skin: [196, 140, 100], hair: [40, 34, 30], hairStyle: 'short', shirt: [70, 90, 140], pants: [40, 48, 70], shoes: [24, 24, 28], helmet: [60, 76, 120], mustache: true, height: 1.06, bulk: 1.2, eye: [40, 30, 22] } },
        { id: 'man_old', name: 'Older man', sex: 'm', role: 'stand', line: 'Back in my day the isles were flat.', style: { sex: 'm', skin: [226, 184, 150], hair: [190, 190, 195], hairStyle: 'bald', shirt: [130, 80, 80], pants: [70, 70, 66], shoes: [40, 34, 30], beard: [200, 200, 205], glasses: true, height: .97, bulk: 1.02, eye: [60, 44, 30] } },
        { id: 'woman_red', name: 'Woman · red dress', sex: 'f', role: 'wander', line: 'Hello there!', style: { sex: 'f', skin: [226, 184, 150], hair: [70, 44, 28], hairStyle: 'long', shirt: [200, 60, 70], skirt: [200, 60, 70], pants: [200, 60, 70], shoes: [180, 60, 60], height: .93, bulk: .88, eye: [88, 56, 36] } },
        { id: 'woman_green', name: 'Woman · green top', sex: 'f', role: 'wander', line: 'Have you seen the fountain?', style: { sex: 'f', skin: [196, 140, 100], hair: [30, 24, 20], hairStyle: 'ponytail', shirt: [70, 170, 110], pants: [60, 70, 100], shoes: [40, 34, 30], height: .95, bulk: .9, eye: [60, 44, 30] } },
        { id: 'woman_shop', name: 'Woman · shopkeeper', sex: 'f', role: 'shop', line: 'Welcome in! Take a look around.', style: { sex: 'f', skin: [150, 98, 66], hair: [24, 18, 14], hairStyle: 'bun', shirt: [220, 220, 226], apron: [235, 190, 60], pants: [80, 80, 90], shoes: [40, 34, 30], height: .94, bulk: .92, eye: [50, 36, 26] } },
        { id: 'girl', name: 'Girl', sex: 'f', role: 'wander', line: 'Tag, you are it!', style: { sex: 'f', skin: [226, 184, 150], hair: [150, 110, 60], hairStyle: 'curly', shirt: [240, 130, 60], skirt: [80, 140, 220], pants: [80, 140, 220], shoes: [240, 240, 240], height: .74, bulk: .8, eye: [80, 50, 30] } },
        { id: 'boy', name: 'Boy', sex: 'm', role: 'wander', line: 'Bet you cannot catch me.', style: { sex: 'm', skin: [196, 140, 100], hair: [40, 40, 44], hairStyle: 'short', shirt: [250, 210, 60], pants: [60, 90, 160], shoes: [230, 230, 230], cap: [200, 60, 60], height: .76, bulk: .88, eye: [50, 36, 26] } }
    ];
    SB.CAST_IDS = SB.CAST.map(c => c.id);
    SB.castInfo = id => SB.CAST.find(c => c.id === id) || SB.CAST[0];
    /* ---- cars: styles you can all drive ---- */
    SB.CARS = [
        { id: 'sedan', name: 'Sedan', about: 'A four-door family car: steady and easy to steer.', body: [200, 60, 60], roof: [170, 44, 44], w: 1.9, l: 3.7, h: 1.15, speed: 13, accel: 8, handling: 1.9 },
        { id: 'muscle', name: 'Muscle car', about: 'Long bonnet, quick off the line, slides a little.', body: [40, 90, 200], roof: [30, 66, 160], w: 1.95, l: 4.1, h: 1.05, speed: 17, accel: 11, handling: 1.5 },
        { id: 'van', name: 'Van', about: 'Tall and slow, but it turns tightly.', body: [230, 230, 235], roof: [200, 200, 208], w: 2.05, l: 4.4, h: 1.85, speed: 11, accel: 6, handling: 2.4 },
        { id: 'taxi', name: 'Taxi', about: 'Yellow, with a roof sign.', body: [250, 205, 60], roof: [230, 180, 40], w: 1.9, l: 3.8, h: 1.2, speed: 13, accel: 8, handling: 2, sign: true },
        { id: 'police', name: 'Police car', about: 'Dark blue with a light bar.', body: [40, 60, 150], roof: [235, 235, 245], w: 1.95, l: 4.0, h: 1.2, speed: 16, accel: 10, handling: 1.9, lights: true },
        { id: 'truck', name: 'Pickup truck', about: 'Big and heavy: pushes enemies out of the way.', body: [120, 150, 110], roof: [100, 130, 92], w: 2.15, l: 4.6, h: 1.4, speed: 10, accel: 5.5, handling: 2.3 },
        { id: 'buggy', name: 'Beach buggy', about: 'Small, fast, open top.', body: [250, 120, 40], roof: [60, 60, 66], w: 1.7, l: 3.0, h: .95, speed: 15, accel: 10, handling: 2.6 },
        { id: 'kart', name: 'Go-kart', about: 'Tiny and twitchy: the quickest way round a corner.', body: [230, 60, 180], roof: [40, 40, 44], w: 1.3, l: 2.2, h: .7, speed: 16, accel: 12, handling: 3.2 },
        { id: 'stock', name: 'Stock car', about: 'A racing bruiser: the highest top speed, but it needs a wide corner.', body: [220, 60, 50], roof: [180, 40, 40], w: 2.0, l: 4.3, h: 1.0, speed: 22, accel: 10, handling: 2.1, sign: true },
        { id: 'cruiser', name: 'Cruiser', about: 'A big soft convertible for the open road.', body: [244, 196, 92], roof: [120, 74, 46], w: 2.05, l: 4.6, h: 1.0, speed: 19, accel: 10.5, handling: 2.3 },
        { id: 'exotic', name: 'Exotic', about: 'A low wide supercar: the fastest thing in the garage.', body: [240, 40, 60], roof: [40, 40, 46], w: 1.9, l: 4.2, h: .85, speed: 24, accel: 14, handling: 2.8 },
        { id: 'hover', name: 'Hover racer', about: 'No wheels, no friction, no sense. Pure fictional speed.', body: [120, 240, 255], roof: [60, 90, 160], w: 1.7, l: 3.6, h: .55, speed: 21, accel: 16, handling: 3.4 }
    ];
    SB.CAR_IDS = SB.CARS.map(c => c.id);
    /* the same driving presets and camera views the kart racer uses */
    SB.DRIVE_PRESETS = DR ? DR.PRESETS : [{ id: 'arcade', name: 'Arcade', about: 'The default handling.' }];
    SB.DRIVE_VIEWS = DR ? DR.VIEWS : [{ id: 'chase', name: '3rd person · chase' }, { id: 'hood', name: '1st person · hood' }, { id: 'bumper', name: '1st person · bumper' }];
    SB.carInfo = id => SB.CARS.find(c => c.id === id) || SB.CARS[0];
    /* ---- tools: guns you pick up and shoot (X), and trampolines you can bounce on ---- */
    SB.TOOLS = [
        { id: 'pistol', name: 'Pistol', kind: 'gun', about: 'Pick it up and press X to shoot; one hit drops a normal enemy.', ammo: 24, rate: .3, dmg: 1, spd: 26, col: [70, 72, 82] },
        { id: 'rifle', name: 'Rifle', kind: 'gun', about: 'Faster shots and a lot more ammo.', ammo: 60, rate: .13, dmg: 1, spd: 32, col: [60, 66, 58] },
        { id: 'shotgun', name: 'Shotgun', about: 'Five pellets in a spread: best up close.', kind: 'gun', ammo: 12, rate: .75, dmg: 1, spd: 21, pellets: 5, spread: .2, col: [110, 78, 50] },
        { id: 'rocket', name: 'Rocket launcher', kind: 'gun', about: 'Slow rockets that explode and clear a group.', ammo: 5, rate: 1.1, dmg: 2, spd: 15, splash: 3, col: [80, 90, 70] },
        { id: 'trampoline', name: 'Trampoline', kind: 'bounce', about: 'A bounce pad: land on it and you fly up. Place it anywhere in the map.', power: 24 }
    ];
    SB.TOOL_IDS = SB.TOOLS.map(t => t.id);
    SB.toolInfo = id => SB.TOOLS.find(t => t.id === id) || SB.TOOLS[0];
    /* ---- power-ups: pick the ability, the object in the game grants it ---- */
    SB.POWERUPS = [
        { id: 'speed', name: 'Speed boost', colour: [255, 140, 40], secs: 12, about: 'Run 60% faster for 12 seconds.' },
        { id: 'jump', name: 'High jump', colour: [90, 200, 255], secs: 12, about: 'Jump 30% higher for 12 seconds.' },
        { id: 'shield', name: 'Shield', colour: [120, 230, 160], secs: 15, about: 'Enemies and shots cannot hurt you for 15 seconds.' },
        { id: 'magnet', name: 'Coin magnet', colour: [250, 210, 60], secs: 12, about: 'Coins fly to you for 12 seconds.' },
        { id: 'double', name: 'Double jump', colour: [190, 130, 255], secs: 15, about: 'One extra jump in the air for 15 seconds.' },
        { id: 'coins2', name: 'Double coins', colour: [240, 240, 120], secs: 15, about: 'Every coin counts twice for 15 seconds.' },
        { id: 'freeze', name: 'Freeze enemies', colour: [150, 220, 255], secs: 8, about: 'Every enemy stops moving for 8 seconds.' },
        { id: 'life', name: 'Extra life', colour: [255, 90, 120], secs: 0, about: 'One more life, straight away.' }
    ];
    SB.POWERUP_IDS = SB.POWERUPS.map(p => p.id);
    SB.powerInfo = id => SB.POWERUPS.find(p => p.id === id) || SB.POWERUPS[0];
    /* ---- movement constants (m, s) ---- */
    SB.PHYS = {
        run: 8.2, crouchWalk: 2.4, accel: 22, decel: 26, skidDecel: 48, turnSlow: 14, turnFast: 4.2,
        jump: 10.8, jumpSpeedBonus: .14, double: 13.4, triple: 17.6, longSpeed: 12, longVy: 8.4, backVy: 15.2, backSpeed: 3.6, sideVy: 14.6,
        gHold: 26, gRelease: 52, terminal: -30, wallSlide: -4.6, wallKickVy: 12.8, wallKickSpeed: 7.6, diveSpeed: 11.5, diveVy: 3.5, poundDelay: .28, poundSpeed: -38, poundRadius: 3.6,
        chainWindow: .3, tripleMinSpeed: 6.5, airAccel: 15, knock: 7.5, knockTime: .4, inv: 1.6, stompBounce: 9.5, punchCd: .36, punchReach: 1.6
    };
    const DEF = { title: 'Sunlit Isles', hero: 'austin', goalStars: 4, health: 8, lives: 3, color: '#4aa8ff', color2: '#ffd84a', enemies: 14, enemyTypes: SB.ENEMY_IDS.slice() };
    A.DEFAULTS.sandbox3d = DEF;
    A.MODES.sandbox3d = { name: 'Open-world 3D movement', controls: 'Arrows move (camera follows), Z jump (chain 3 for a triple), X punch / dive in air / get into a car (X again gets out), X with a gun shoots, C crouch / ground pound in air; crouch + Z = long jump / backflip; jump at a wall to wall-kick', genres: ['platformer_3d', 'open_world_3d', 'action_adventure'] };

    /* ---- the world ---- */
    SB.PIT = { x0: 12, z0: -42, x1: 42, z1: -10 };   /* the default lava pit: the ground is cut around it */
    SB.world = () => {
        const S = [], decor = [], add = (b, col, top) => { b.col = col; if (top) b.top = top; S.push(b); return b; }, G = [90, 160, 80], ROCK = [150, 120, 90], STONE = [170, 170, 180];
        // mountain: three tiers, each reached by a gentle ramp
        add(N3.box(0, 0, 28, 28, 3.2, 22), ROCK, [100, 170, 80]);
        add(N3.box(5, 3.2, 28, 14, 3.2, 12), ROCK, [100, 170, 80]);
        add(N3.box(9, 6.4, 28, 6, 3.2, 8), ROCK, [110, 180, 90]);
        for (const [x0, z0, x1, z1, h0, h1, ax] of [[-6, 5, 6, 17, 0, 3.2, 'z'], [-12, 26, -2, 30, 3.2, 6.4, 'x'], [-2, 26, 6, 30, 6.4, 9.6, 'x']]) { const b = { x0, z0, x1, z1, y0: 0, y1: Math.max(h0, h1), ramp: { axis: ax, h0, h1 }, col: STONE }; S.push(b); }
        // note: ramps 2 and 3 sit on top of the tiers below them
        S[S.length - 2].y0 = 3.2; S[S.length - 1].y0 = 6.4;
        // wall-kick shaft: two tall walls 2.4 apart, cap on top of the far one
        add(N3.box(-29.7, 0, -3, .6, 11, 6), [200, 190, 170]);
        add(N3.box(-26.7, 0, -3, .6, 11, 6), [200, 190, 170]);
        add(N3.box(-24.5, 10, -3, 4.8, 1, 6), [200, 190, 170], [230, 220, 120]);
        // fenced yard + crates + stone blocks to practise movement on
        for (let i = 0; i < 6; i++) add(N3.box(-8 + i * 1.8, 0, -14, 1.2, 1.2 + (i % 3) * .9, 1.2), [190, 140, 80], [215, 170, 100]).crate = i < 4;
        add(N3.box(6, 0, -6, 3, 1.3, 3), STONE); add(N3.box(11, 0, -6, 3, 2.6, 3), STONE); add(N3.box(16, 0, -6, 3, 3.9, 3), STONE);
        add(N3.box(24, 0, 10, 10, 1, 10), [190, 170, 120], [220, 200, 140]);
        // long platforms of a lava course (pit x 10..42, z -42..-10 is void/lava)
        const P = [[14, -26, 4.4, 1.0], [21, -26, 4, 1.6], [28.5, -26, 4, 2.4], [37, -26, 4, 3.2], [40, -18, 4, 4.2], [34, -12.5, 4.4, 5.4]];
        P.forEach((p, i) => add(N3.box(p[0], p[3] - .9, p[1], p[2], .9, p[2]), [210, 130, 70], [250, 200, 110]).pad = i);
        add(N3.box(10.5, 0, -26, 2.4, 1.0, 4.4), [210, 130, 70], [250, 200, 110]); // entry step
        // trees (decor, solid trunks)
        const r = rng(11); for (let i = 0; i < 30; i++) { const x = (r() - .5) * 84, z = (r() - .5) * 84; if (Math.hypot(x, z - 28) < 20 || (x > 6 && x < 44 && z < -8 && z > -44) || (x < -22 && x > -34 && Math.abs(z) < 8) || Math.hypot(x, z) < 6 || Math.abs(x - 24) < 7 && Math.abs(z - 10) < 7) continue; const b = add(N3.box(x, 0, z, .9, 3.2, .9), [110, 76, 46]); b.tree = true; }
        const solids = S.slice();
        const half = 45, groundFn = (x, z) => (Math.abs(x) > half || Math.abs(z) > half) ? -60 : (x > 12 && x < 42 && z < -10 && z > -42) ? -10 : 0;
        return { S: solids, half, groundFn };
    };
    const COINS = (() => { const c = []; for (let i = 0; i < 8; i++) c.push([-12 + Math.cos(i / 8 * 6.283) * 4, .8, -26 + Math.sin(i / 8 * 6.283) * 4]); for (let i = 0; i < 8; i++) c.push([-3 + i * .75, .8 + i * .38, 6 + i * 1.5 + 0]); for (let i = 0; i < 6; i++) c.push([-12 + i * 2, 4.2 + i * .53, 28]); for (let i = 0; i < 6; i++) c.push([14 + i * 4.2, 2.2 + i * .5, -26]); for (let i = 0; i < 6; i++) c.push([8, .8, -8 + i * 2.2 - 12]); for (let i = 0; i < 8; i++) c.push([36 + Math.cos(i / 8 * 6.283) * 5, .8, 28 + Math.sin(i / 8 * 6.283) * 5]); for (let i = 0; i < 6; i++) c.push([-20 + i * 2.2, .8, 18 - i * 1.5]); for (let i = 0; i < 5; i++) c.push([-38 + i * 1.6, .8, 20 + (i % 2) * 2]); return c; })();
    const REDS = [[-20, 1, -26], [10, 10.4, 25], [-24.5, 11.4, -3], [-36, 1, -34], [41, 1, 38], [-4, 1, 40], [26, 2, 12], [16, 5, -6]];
    const GOOMBAS = [[-16, -8], [-18, 6], [-10, 16], [8, -18], [16, 2], [24, 22], [34, 30], [-34, 24], [-22, 36], [4, 36], [-4, -30], [40, 8], [-36, -14], [30, -4]];
    const STARS = [{ id: 'mountain', name: 'On top of the mountain', x: 9, y: 11.2, z: 28 }, { id: 'tower', name: 'Climb the wall-kick tower', x: -24.5, y: 12, z: -3 }, { id: 'course', name: 'Cross the lava course', x: 34, y: 7, z: -12.5 }, { id: 'coins', name: '50 coins', x: 0, y: 1.5, z: -4, hidden: true }, { id: 'reds', name: 'Eight red coins', x: 0, y: 1.5, z: -8, hidden: true }, { id: 'king', name: 'Defeat the King Walker', x: 28, y: 1.8, z: 28, hidden: true }];
    SB.STARS = STARS;
    /* ---- 2.5D side-scrolling course (classic side-scrolling / Crash style): the same 3D hero, camera and physics, locked to one plane.
     * Difficulty climbs along the course using presets/progression.json-style pacing: gaps widen, platforms rise, more walkers per section. ---- */
    SB.course = (seed, length, walkers) => {
        const r = rng(seed || 7), L = length || 240, S = [], coins = [], reds = [], goombas = [], stars = [], add = (b, col, top) => { b.col = col; if (top) b.top = top; S.push(b); return b; };
        let x = 0, y = 0, sec = 0; const GR = [90, 160, 80], TOPC = [110, 180, 90];
        add(N3.box(8, -2, 0, 20, 2 + 0, 6), [150, 120, 90], TOPC); x = 18; // start platform (top at y 0)
        S[0].y0 = -4; S[0].y1 = 0;
        while (x < L) {
            const t = x / L, gap = 2.2 + t * 3.2 + r() * 1.2, dy = Math.min(1.5, Math.round((r() - .4) * (1.2 + t * 2.4) * 2) / 2), w = 8 + r() * 7 - t * 3;
            x += gap; y = Math.max(0, Math.min(7, y + dy)); const cx = x + w / 2;
            add(N3.box(cx, y - 4, 0, w, 4, 6), [150, 120, 90], TOPC);
            const n = 3 + Math.floor(r() * 3); for (let i = 0; i < n; i++) coins.push([x + 1 + i * (w - 2) / n, y + .8 + (i % 2) * .6, 0]);
            if (walkers !== 0 && t > .12 && w > 9) for (let e = 0; e < Math.min(2, 1 + Math.floor(t * 2 + r())); e++) goombas.push([x + 4.5 + e * 2.6, 0]);
            if (sec % 4 === 2) add(N3.box(cx, y + 2.6, 0, 3, .6, 3), [210, 130, 70], [250, 200, 110]);
            if (sec % 5 === 3) reds.push([cx, y + 3.6, 0]);
            x += w; sec++;
        }
        stars.push({ id: 'flag', name: 'Reach the end of the course', x: x - 3, y: y + 1.2, z: 0 });
        add(N3.box(x - 3, y - 4, 0, 14, 4, 6), [150, 120, 90], TOPC);
        const groundFn = () => -40;
        return { world: { S, half: x + 40, groundFn }, coins: coins.map(c => c), reds, goombas, stars, king: null, start: [2, 0], minX: -4, length: x };
    };
    A.DEFAULTS.side3d = Object.assign({}, DEF, { title: 'Sunlit Run', plane: 'side', length: 240, walkers: 1, goalStars: 1, health: 6, lives: 3 });
    A.MODES.side3d = { name: '3D side-scroller (2.5D)', controls: 'Left/Right run, Z jump (chain 3 for a triple), X punch / dive, C crouch / ground pound, crouch + Z = long jump, jump at a wall to wall-kick', genres: ['sidescroller_3d'] };
    A.side3d = (cfg, o) => A.sandbox3d(Object.assign({}, A.DEFAULTS.side3d, cfg, { plane: 'side' }), o || {});

    /* ---- a 3D platformer world built from the 3D level builder (P.level3d) ----
     * Buildings become solid boxes that wear their facade skin (or the picture the user uploaded), ramps stay ramps,
     * props are blocky, stars are the stars to collect, the enemy tool spawns the enemy kind it was set to, and the spawn
     * tool is where the player starts. Textures come in as cfg.facades (key -> {w,h,data}) when the editor can decode
     * them; anything else is drawn with its procedural facade. */
    SB.PROP3D = { tree: [[2.2, 5, [110, 74, 40], 0, 'tree']], pine: [[2, 4.6, [100, 70, 40], 0, 'tree']], bush: [[1.4, .9, [60, 140, 70]]], rock: [[1.3, 1.1, [130, 130, 138]]], crate: [[1, 1, [170, 120, 60]]], barrel: [[.8, 1, [150, 90, 50]]], bench: [[1.6, .6, [160, 110, 60]]], lamp: [[.22, 3.4, [70, 70, 76]]], sign: [[.2, 2.2, [90, 70, 50]]], car: [[2.2, 1.2, [200, 50, 50]]], fence: [[3, 1, [190, 170, 130]]], cone: [[.5, .7, [250, 120, 30]]], hydrant: [[.4, .8, [210, 40, 40]]], trash_can: [[.6, .9, [100, 106, 116]]], rail: [[3, .9, [180, 184, 196]]], chest: [[.9, .7, [150, 100, 50]]], torch: [[.2, 1.8, [110, 74, 40]]] };
    SB.fromLevel = (L, cfg) => {
        const S = [], coins = [], reds = [], goombas = [], stars = [], npcs = [], cars = [], tools = [], pads = [], powers = [], hazards = [], modelList = [];
        /* models the level refers to by id: characters and objects built in the 3D sprite builder. The editor puts
           them in the level payload, so a placed model travels with the map into the browser preview and the PC build. */
        const modelMap = (L && L.models) || (cfg && cfg.models) || {};
        const half = Math.max(20, Math.min(120, L.half || 45)), ch = v => Math.max(-half, Math.min(half, +v || 0)), sp0 = L.spawn || { x: 0, z: 0 };
        let si = 0;
        for (let oi = 0; oi < (L.objs || []).length; oi++) {
            const o = L.objs[oi];
            const x = ch(o.x), z = ch(o.z), col = o.col || [150, 140, 120];
            if (o.t === 'building') {
                const w = Math.max(2, o.w || 8), d = Math.max(2, o.d || 8), h = Math.max(1, o.h || 10);
                /* the poster hangs on the side of the building that faces the map's spawn, so it is seen from the start */
                const pdx = sp0.x - x, pdz = sp0.z - z;
                S.push({ x0: x - w / 2, x1: x + w / 2, z0: z - d / 2, z1: z + d / 2, y0: 0, y1: h, col, top: col.map(v => Math.max(0, v - 40)), facade: o.skin || 'plain', building: true, poster: o.poster || null, roof: o.roof || null, pface: Math.abs(pdx) > Math.abs(pdz) ? (pdx > 0 ? 'e' : 'w') : (pdz > 0 ? 's' : 'n'), src: oi });
            } else if (o.t === 'ramp') {
                const w = Math.max(2, o.w || 6), d = Math.max(2, o.d || 8), h = Math.max(.5, o.h || 2.5), ax = o.axis === 'x' ? 'x' : 'z';
                S.push({ x0: x - w / 2, x1: x + w / 2, z0: z - d / 2, z1: z + d / 2, y0: 0, y1: h, col, ramp: { axis: ax, h0: 0, h1: h }, src: oi });
            } else if (o.t === 'prop') {
                const parts = SB.PROP3D[String(o.id || '').replace('prop_', '')] || [[1, 1, col]];
                for (const p of parts) { const s = p[0], h = p[1], y0 = p[3] || 0, b = { x0: x - s / 2, y0, z0: z - s / 2, x1: x + s / 2, y1: y0 + h, z1: z + s / 2, col: p[2], src: oi }; if (p[4] === 'tree') b.tree = true; S.push(b); }
            } else if (o.t === 'star') stars.push({ id: 'star' + si, name: o.name || 'Star ' + (++si), x, y: 1.1, z, src: oi });
            else if (o.t === 'health') coins.push([x, 1, z, oi]);
            else if (o.t === 'ammo') for (let i = 0; i < 5; i++) coins.push([x + (i - 2) * .55, 1, z, oi]);
            else if (o.t === 'enemy') goombas.push([x, z, SB.enemyInfo(o.kind).id, oi]);
            else if (o.t === 'npc') npcs.push({ x, z, look: o.look, sex: o.sex, name: o.name, role: o.role, line: o.line, body: o.body, outfit: o.outfit, clothKey: o.clothKey, faceKey: o.faceKey, model: o.model ? modelMap[o.model] : null, src: oi });
            else if (o.t === 'car') cars.push({ x, z, style: o.style, col: o.col, yaw: o.yaw || 0, src: oi });
            else if (o.t === 'tool') { const T = SB.toolInfo(o.tool); if (T.kind === 'bounce') pads.push({ x, z, power: T.power, r: 1.6, src: oi }); else tools.push({ x, z, tool: T.id, src: oi }); }
            else if (o.t === 'powerup') powers.push({ x, z, power: SB.powerInfo(o.power).id, src: oi });
            else if (o.t === 'hazard') hazards.push({ x, z, w: Math.max(2, o.w || 6), d: Math.max(2, o.d || 6), kind: o.kind === 'water' ? 'water' : 'lava', src: oi });
            else if (o.t === 'model') {
                const md = modelMap[o.model];
                if (md) modelList.push({ model: md, x, z, yaw: +o.yaw || 0, scale: Math.max(.2, Math.min(4, o.scale == null ? 1 : +o.scale)), src: oi });
            }
        }
        if (!stars.length) stars.push({ id: 'star0', name: 'Find the goal', x: ch(half - 8), y: 1.1, z: 0 });
        const sp = L.spawn || { x: 0, z: 0 };
        return { world: { S, half, groundFn: () => 0 }, coins, reds, goombas, stars, npcs, cars, tools, pads, powers, hazards, models: modelList, king: null, start: [ch(sp.x), ch(sp.z)], minX: -half, length: half * 2 };
    };

    A.sandbox3d = (cfg, o) => {
        const C = Object.assign({}, DEF, cfg), r = rng(o.seed || 1), P = SB.PHYS, LV = C.level3d && C.level3d.objs && C.level3d.objs.length ? SB.fromLevel(C.level3d, C) : null, LY = o.layout || (C.plane === 'side' ? SB.course(o.seed || 7, C.length, C.walkers) : null), Wd = LV ? LV.world : LY ? LY.world : SB.world(), grid = N3.grid(Wd.S, 8);
        const types = (Array.isArray(C.enemyTypes) ? C.enemyTypes.slice() : String(C.enemyTypes || '').split(',')).map(v => String(v).trim()).filter(id => SB.ENEMY_IDS.indexOf(id) >= 0);
        const typeList = types.length ? types : SB.ENEMY_IDS.slice(), wantEn = Math.max(0, Math.min(60, C.enemies == null ? 14 : +C.enemies)), spots = LV ? LV.goombas : LY ? LY.goombas : GOOMBAS;
        const mkEnemy = (x, z, type, i, src) => ({ x, z, hx: x, hz: z, y: 0, yaw: r() * 6, type, info: SB.enemyInfo(type), st: 'patrol', t: r() * 3, dead: 0, sq: 0, id: i, src: src, vy: 0, ph: r() * 6, cd: 1 + r() * 2, wind: 0, dash: 0, dx: 0, dz: 0, inv: 0 });
        /* the hero can wear an uploaded outfit and face too: the editor puts them into cfg.heroStyle */
        const heroBase = C.heroStyle || An.STYLES[C.hero] || An.STYLES.austin;
        const hero = Cl && (C.heroBody || C.heroOutfit || C.heroCloth || C.heroFace) ? Cl.style(heroBase, { body: C.heroBody, outfit: C.heroOutfit, clothTex: C.heroCloth, faceTex: C.heroFace }) : heroBase, act = An.actor(hero, (o.seed || 1) + 5);
        const starSrc = LV ? LV.stars : LY ? LY.stars : STARS;
        const s = { status: 'play', score: 0, t: 0, coins: 0, reds: 0, stars: 0, health: C.health, lives: C.lives, starList: starSrc.map(x => ({ id: x.id, name: x.name, got: false, x: x.x, y: x.y, z: x.z, show: !x.hidden, src: x.src })), goal: Math.max(1, Math.min(C.goalStars || 4, starSrc.length || 1)), msg: '', msgT: 0, hurtT: 0, kind: 'idle', chain: 0, chainT: 0, last: {}, shake: 0, world: Wd, anim: act, hits: 0, stomps: 0, pounds: 0, crates: 0, log: [], shots: [], editorSel: -1 };
        /* the map's Spawn tool is where the hero starts (a map with no spawn starts at the middle) */
        const p = s.p = { x: LV ? LV.start[0] : LY ? LY.start[0] : 0, y: 0, z: LV ? LV.start[1] : LY ? LY.start[1] : -2, r: .42, h: 1.55, vx: 0, vy: 0, vz: 0, yaw: 0, groundFn: Wd.groundFn, speed: 0 }; s.safe = { x: p.x, z: p.z }; s.cam = { yaw: 0, x: 0, y: 3, z: -8, pitch: 0 };
        s.coinList = (LV ? LV.coins : LY ? LY.coins : COINS).map((c, i) => ({ x: c[0], y: c[1], z: c[2], got: false, id: i, src: c[3] })); s.redList = (LV ? LV.reds : LY ? LY.reds : REDS).map((c, i) => ({ x: c[0], y: c[1], z: c[2], got: false, id: i, src: c[3] }));
        s.en = spots.slice(0, wantEn).map((g, i) => mkEnemy(g[0], g[1], g[2] || typeList[i % typeList.length], i, g[3]));
        s.king = { x: 28, z: 28, y: 9.6 - 9.6 + 0, hp: 3, st: 'idle', t: 0, yaw: 0, inv: 0, dead: 0, sq: 0, vy: 0 };
        s.king.y = 0; if (LY) { if (LY.king) { s.king.x = LY.king[0]; s.king.z = LY.king[1]; } else { s.king.dead = 1; s.king.sq = 0; } } else if (LV) { s.king.dead = 1; s.king.sq = 0; }
        /* ---- people, cars, tools and power-ups placed in the 3D level builder ---- */
        s.npcs = ((LV && LV.npcs) || []).slice(0, 40).map((n, i) => {
            const c = SB.castInfo(n.look), base = Object.assign({}, c.style, n.sex ? { sex: n.sex } : {});
            const cTex = C.cloth && C.cloth[n.clothKey], fTex = C.faces && C.faces[n.faceKey];
            const st = Cl && (n.body || n.outfit || cTex || fTex) ? Cl.style(base, { body: n.body, outfit: n.outfit, clothTex: cTex, faceTex: fTex }) : base;
            const a = An.actor(st, (o.seed || 1) + 11 + i);
            /* a person can wear a block-built character instead of the preset look: the same walking, talking and
               roles, drawn by the 3D sprite renderer */
            if (n.model) a.style = Object.assign({}, a.style || {}, { model: n.model });
            return { x: n.x, z: n.z, hx: n.x, hz: n.z, gx: n.x, gz: n.z, y: 0, yaw: r() * 6, act: a, name: n.name || c.name, role: SB.roleInfo(n.role || c.role).id, line: n.line || c.line, sex: n.sex || c.sex, look: c.id, body: n.body, outfit: n.outfit, t: r() * 2, said: -99, spd: 0, id: i, src: n.src };
        });
        s.cars = ((LV && LV.cars) || []).slice(0, 12).map((c, i) => { const st = SB.carInfo(c.style); return { x: c.x, z: c.z, y: 0, yaw: c.yaw || 0, v: 0, st: st, col: c.col || st.body, id: i, src: c.src }; });
        /* characters and objects built in the 3D sprite builder and placed in the map */
        s.modelList = ((LV && LV.models) || []).slice(0, 80);
        s.toolList = ((LV && LV.tools) || []).map((q, i) => ({ x: q.x, y: 0, z: q.z, tool: q.tool, got: false, id: i, src: q.src }));
        s.padList = ((LV && LV.pads) || []).map((q, i) => ({ x: q.x, y: 0, z: q.z, r: q.r || 1.6, power: q.power || 17, id: i, src: q.src }));
        s.powerList = ((LV && LV.powers) || []).map((q, i) => ({ x: q.x, y: 0, z: q.z, power: q.power, got: false, id: i, src: q.src }));
        s.hazardList = ((LV && LV.hazards) || []).map((q, i) => ({ x: q.x, z: q.z, w: q.w, d: q.d, kind: q.kind, id: i, src: q.src }));
        s.power = null; s.weapon = null; s.drive = null; s.driveCam = ['chase', 'hood', 'bumper'].indexOf(C.driveCam) >= 0 ? C.driveCam : 'chase'; s.drivePreset = DR && DR.preset(C.drivePreset).id === C.drivePreset ? C.drivePreset : 'arcade'; s.pShots = []; s.powerJumped = false;
        const say = (m, t) => { s.msg = m; s.msgT = t || 120; s.log.push(m); };
        const addScore = n => { s.score += n; };
        const powerOn = id => !!(s.power && s.power.id === id && s.power.t > 0);
        const nearCar = () => { let best = null, bd = 2.7; for (const c of s.cars) { const d = Math.hypot(c.x - p.x, c.z - p.z); if (d < bd) { bd = d; best = c; } } return best; };
        const edge = (k, n) => { const v = !!k[n], w = !!s.last[n]; s.last[n] = v; return v && !w; };
        const starGet = id => { const st = s.starList.find(x => x.id === id); if (!st || st.got) return; st.got = true; s.stars++; addScore(1000); say('STAR GET!  ' + st.name, 220); s.health = C.health; if (s.stars >= s.goal) s.status = 'win'; };
        const hurt = (n, fx, fz) => { if (s.hurtT > 0 || s.kind === 'dead' || powerOn('shield')) return; s.health -= n; s.hurtT = P.inv; s.hits++; s.shake = 12; const l = Math.hypot(fx, fz) || 1; p.vx = fx / l * P.knock; p.vz = fz / l * P.knock; p.vy = Math.max(p.vy, 5); s.kind = 'hurt'; s.kt = P.knockTime; act.play('hurt', { replace: true }); if (s.health <= 0) { s.lives--; s.kind = 'dead'; s.kt = 1.2; act.play('die'); say(s.lives > 0 ? 'OUCH!' : 'GAME OVER', 120); } };
        const respawn = () => { p.x = s.safe.x; p.z = s.safe.z; p.y = Wd.groundFn(p.x, p.z) < -5 ? 0 : 0; p.vx = p.vy = p.vz = 0; s.health = C.health; s.kind = 'idle'; s.hurtT = 1.2; act.layers = []; };
        const horizSpeed = () => Math.hypot(p.vx, p.vz);
        const setVel = (sp, yaw) => { p.vx = Math.sin(yaw) * sp; p.vz = Math.cos(yaw) * sp; };
        const startAnim = (name, o2) => act.play(name, Object.assign({ mask: 'full', replace: true }, o2 || {}));
        s.step = k => {
            const dt = 1 / 60; if (s.status !== 'play') return; s.t += dt;
            if (s.drive) { driveStep(k, dt); return; }   /* in a car: the car moves, not the walking controls */
            if (C.plane === 'side') { k = Object.assign({}, k, { ArrowUp: s.kind === 'ledge' && !!(k.ArrowLeft || k.ArrowRight || k.ArrowUp), ArrowDown: false }); s.cam.yaw = 0; p.z = 0; p.vz = 0; }
            const zP = edge(k, 'z'), xP = edge(k, 'x'), cP = edge(k, 'c'), zH = !!k.z, cH = !!k.c;
            if (xP && !s.drive) { const car = nearCar(); if (car) { s.drive = car; car.v = 0; car.drift = 0; car.boost = 0; s.kind = 'idle'; p.vx = p.vz = p.vy = 0; say('In the ' + car.st.name.toLowerCase() + ': Up to drive, Left/Right to steer, hold C to drift, V changes view, X to get out.', 180); } }
            const ax = (k.ArrowRight ? 1 : 0) - (k.ArrowLeft ? 1 : 0), fw = (k.ArrowUp ? 1 : 0) - (k.ArrowDown ? 1 : 0), mag = Math.min(1, Math.hypot(ax, fw));
            const cam = s.cam, fx = Math.sin(cam.yaw), fz = Math.cos(cam.yaw), rx = Math.cos(cam.yaw), rz = -Math.sin(cam.yaw);
            const wx = rx * ax + fx * fw, wz = rz * ax + fz * fw, wantYaw = mag > 0 ? Math.atan2(wx, wz) : p.yaw;
            s.hurtT = Math.max(0, s.hurtT - dt); s.msgT = Math.max(0, s.msgT - 1); s.shake = Math.max(0, s.shake - 1);
            if (s.power) { s.power.t -= dt; if (s.power.t <= 0) { s.power = null; say('Power-up over', 70); } }
            if (s.weapon) s.weapon.cd = Math.max(0, s.weapon.cd - dt);
            if (s.chainT > 0) { s.chainT -= dt; if (s.chainT <= 0) { s.chainT = 0; s.chain = 0; } } s.pc = Math.max(0, (s.pc || 0) - dt);
            const sp = horizSpeed(), kind = s.kind, grounded = p.ground;
            /* --- states --- */
            if (kind === 'dead') { s.kt -= dt; p.vx *= .9; p.vz *= .9; if (s.kt <= 0) { if (s.lives <= 0) s.status = 'lose'; else respawn(); } }
            else if (kind === 'hurt') { s.kt -= dt; p.vy -= P.gRelease * dt; if (s.kt <= 0 && grounded) s.kind = 'idle'; else if (s.kt <= -1) s.kind = 'idle'; }
            else if (kind === 'ledge') { p.vx = p.vz = p.vy = 0; s.kt -= dt; if ((zP || k.ArrowUp) && s.kt < 0) { s.kind = 'climb'; s.kt = .42; startAnim('pick_up_box', { speed: 1.6 }); } else if (cP || k.ArrowDown) { s.kind = 'air'; p.vy = -1; act.stop('ledge_hang', .1); } }
            else if (kind === 'climb') { p.vx = p.vz = p.vy = 0; s.kt -= dt; if (s.kt <= 0) { p.x -= s.ledge.nx * (p.r + .3); p.z -= s.ledge.nz * (p.r + .3); p.y = s.ledge.top; s.kind = 'idle'; act.stop(); } }
            else if (kind === 'pound') {
                s.kt -= dt; if (s.kt > 0) { p.vx = p.vz = 0; p.vy = 0; } else { p.vy = P.poundSpeed; p.vx = p.vz = 0; }
                if (grounded && s.kt <= 0) { s.kind = 'poundland'; s.kt = .35; s.pounds++; s.shake = 14; p.vy = 0; for (const e of s.en) if (!e.dead && Math.hypot(e.x - p.x, e.z - p.z) < P.poundRadius) killEn(e, 'pound'); for (const b of grid.near(p.x, p.z, P.poundRadius)) if (b.crate && !b.broken && Math.hypot((b.x0 + b.x1) / 2 - p.x, (b.z0 + b.z1) / 2 - p.z) < P.poundRadius) breakCrate(b); kingHit('pound'); }
            }
            else if (kind === 'poundland') { s.kt -= dt; p.vx = p.vz = 0; if (s.kt <= 0) { s.kind = 'idle'; act.stop('ground_pound', .1); } }
            else if (kind === 'slide') { s.kt -= dt; const f = Math.max(0, horizSpeed() - 9 * dt), yw = Math.atan2(p.vx, p.vz); setVel(f, yw); if (s.kt <= 0 || f < 1.5) { s.kind = 'idle'; act.stop('belly_slide', .12); } if (zP) { s.kind = 'air'; p.vy = 9.5; act.stop('belly_slide', .1); startAnim('jump', { hold: true }); } }
            else { /* idle / run / crouch / air / wallslide / skid */
                const crouching = grounded && cH && mag < .2 + (sp > 3 ? 1 : 0) * 0 || grounded && cH;
                if (grounded) {
                    p.pound = false; if (kind === 'air' || kind === 'wallslide') { landed(); }
                    // steering + speed
                    const target = (cH ? P.crouchWalk : P.run) * mag * (powerOn('speed') ? 1.6 : 1); let heading = p.yaw;
                    if (mag > 0) {
                        const d = angDiff(heading, wantYaw);
                        if (sp > 5.2 && Math.abs(d) > 2.4 && s.kind !== 'crouch') { s.kind = 'skid'; s.skidYaw = wantYaw; }
                        if (s.kind === 'skid') { const ns = Math.max(0, sp - P.skidDecel * dt); setVel(ns, heading); if (ns < 1.5) { s.kind = 'idle'; p.yaw = s.skidYaw; heading = p.yaw; } else if (zP) { s.kind = 'air'; heading = s.skidYaw; p.yaw = heading; setVel(5, heading); p.vy = P.sideVy; s.chain = 0; startAnim('side_flip', { hold: true }); s.jumpKind = 'side'; } }
                        if (s.kind !== 'skid') { const turn = lerp(P.turnSlow, P.turnFast, clamp(sp / P.run, 0, 1)) * dt; heading += clamp(d, -turn, turn); p.yaw = heading; }
                    }
                    if (s.kind !== 'skid') {
                        const cur = sp, nsp = cur + clamp(target - cur, -P.decel * dt, P.accel * dt); setVel(mag > 0 || nsp > .1 ? nsp : 0, mag > 0 ? p.yaw : Math.atan2(p.vx, p.vz) || p.yaw);
                        if (mag === 0 && nsp < .2) p.vx = p.vz = 0; s.kind = cH ? 'crouch' : nsp > .3 ? 'run' : 'idle';
                    }
                    /* jump */
                    if (zP && s.kind !== 'skid') {
                        const cur = horizSpeed(); s.jumpKind = 'single';
                        if (cH && cur > 5) { s.jumpKind = 'long'; p.vy = P.longVy; setVel(Math.max(cur, P.longSpeed), p.yaw); startAnim('long_jump', { hold: true }); s.chain = 0; }
                        else if (cH && cur < 3.2) { s.jumpKind = 'back'; p.vy = P.backVy; setVel(-P.backSpeed, p.yaw); startAnim('backflip', { hold: true }); s.chain = 0; }
                        else {
                            const n = s.chainT > 0 ? s.chain : 0, jm = powerOn('jump') ? 1.3 : 1;
                            if (n === 1) { p.vy = (P.double + cur * .05) * jm; s.jumpKind = 'double'; s.chain = 2; startAnim('double_jump', { hold: true }); }
                            else if (n === 2 && cur >= P.tripleMinSpeed) { p.vy = P.triple * jm; s.jumpKind = 'triple'; s.chain = 0; startAnim('triple_jump', { hold: true }); }
                            else { p.vy = (P.jump + cur * P.jumpSpeedBonus) * jm; s.chain = 1; startAnim('jump', { hold: true }); }
                            s.chainT = 0;
                        }
                        s.kind = 'air'; p.ground = false; s.jumps = (s.jumps || 0) + 1;
                    } else if (xP && s.pc <= 0 && s.kind !== 'skid') { s.pc = P.punchCd; act.play('punch', { mask: 'upper' }); punch(); }
                    if (!zP && s.kind === 'crouch') { if (!act.playing('crouch')) startAnim('crouch', { loop: true, hold: true }); } else if (s.kind !== 'crouch' && act.playing('crouch')) act.stop('crouch', .1);
                } else {
                    /* airborne */
                    if (s.kind !== 'air' && s.kind !== 'wallslide') { s.kind = 'air'; if (!s.jumpKind) s.jumpKind = 'fall'; }
                    const prevKind = s.kind; s.kind = 'air';
                    // air steering toward input (limited, SMW-style: speed moves toward target)
                    if (mag > 0 && s.jumpKind !== 'long' && s.jumpKind !== 'dive') { const cur = horizSpeed(), cy = Math.atan2(p.vx, p.vz), tgt = P.run * mag, ns = clamp(cur + clamp(tgt - cur, -P.airAccel * dt, P.airAccel * dt * (cur < 3 ? 1.4 : .6)), 0, Math.max(cur, P.run)); const nvx = p.vx + wx * P.airAccel * dt * mag, nvz = p.vz + wz * P.airAccel * dt * mag, l = Math.hypot(nvx, nvz) || 1, cap = Math.max(ns, Math.min(l, Math.max(cur, P.run))); if (s.jumpKind !== 'back') { p.vx = nvx / l * cap; p.vz = nvz / l * cap; } else { p.vx = nvx / l * cap; p.vz = nvz / l * cap; } if (cur > .5 && s.jumpKind !== 'back' && s.jumpKind !== 'side') p.yaw += clamp(angDiff(p.yaw, Math.atan2(p.vx, p.vz)), -8 * dt, 8 * dt); }
                    if (zP && powerOn('double') && !s.powerJumped) { s.powerJumped = true; p.vy = Math.max(p.vy, P.double * .95); s.jumpKind = 'double'; startAnim('double_jump', { hold: true }); }
                    // gravity (variable by held jump button)
                    const holding = zH && p.vy > 0 && s.jumpKind !== 'dive';
                    p.vy = Math.max(P.terminal, p.vy - (holding ? P.gHold : P.gRelease) * dt);
                    // actions in the air
                    if (cP && s.kind === 'air') { s.kind = 'pound'; s.kt = P.poundDelay; startAnim('ground_pound', { hold: true }); s.jumpKind = 'pound'; }
                    else if (xP && s.jumpKind !== 'dive') { s.jumpKind = 'dive'; setVel(P.diveSpeed, p.yaw); p.vy = Math.max(p.vy, P.diveVy); startAnim('dive', { hold: true }); }
                    // wall slide / kick / ledge
                    const w = p.wall;
                    if (w && p.vy < .5 && !(s.kind === 'pound')) {
                        const into = -(wx * w.nx + wz * w.nz);
                        // ledge: wall top just above head height
                        const top = w.box && w.box.y1, headY = p.y + p.h;
                        if (top && !w.box.ramp && p.vy <= 0 && top - headY > -.45 && top - headY < .5 && (into > .3 || mag === 0) && s.jumpKind !== 'dive') { s.kind = 'ledge'; s.kt = .25; s.ledge = { nx: w.nx, nz: w.nz, top: top }; p.y = top - p.h * .96; p.vy = 0; p.yaw = Math.atan2(-w.nx, -w.nz); startAnim('ledge_hang', { hold: true }); s.jumpKind = 'ledge'; }
                        else if (into > .3 && p.vy < 0 && w.box && w.box.y1 - p.y > 1.2 && !w.box.tree) { s.kind = 'wallslide'; p.vy = Math.max(p.vy, P.wallSlide); if (!act.playing('wall_slide')) startAnim('wall_slide', { hold: true }); p.yaw = Math.atan2(-w.nx, -w.nz); if (zP) { p.vy = P.wallKickVy; p.vx = w.nx * P.wallKickSpeed; p.vz = w.nz * P.wallKickSpeed; p.yaw = Math.atan2(w.nx, w.nz); s.jumpKind = 'kick'; s.kind = 'air'; s.kicks = (s.kicks || 0) + 1; startAnim('wall_kick', { hold: true }); s.chain = 0; } }
                    } else if (act.playing('wall_slide')) act.stop('wall_slide', .08);
                    if (zP && w && s.kind === 'air' && p.vy < 4 && w.box && !w.box.tree && w.box.y1 - p.y > 1.0) { p.vy = P.wallKickVy; p.vx = w.nx * P.wallKickSpeed; p.vz = w.nz * P.wallKickSpeed; p.yaw = Math.atan2(w.nx, w.nz); s.jumpKind = 'kick'; s.kicks = (s.kicks || 0) + 1; startAnim('wall_kick', { hold: true }); s.chain = 0; }
                }
            }
            /* --- move + collide --- */
            const prevGround = p.ground, prevVy = p.vy;
            p.vx = clamp(p.vx, -20, 20); p.vz = clamp(p.vz, -20, 20);
            const dx = p.vx * dt, dz = p.vz * dt, body = p; body.vx = dx; body.vz = dz; const vyKeep = p.vy; body.vy = vyKeep * dt;
            const near = grid.near(p.x, p.z, 4 + Math.hypot(dx, dz)); N3.collide(near, body, .55); body.vy = vyKeep; body.vx = dx / dt; body.vz = dz / dt; if (body.ground) body.vy = Math.min(0, vyKeep) === vyKeep ? 0 : vyKeep; if (body.hitHead) body.vy = Math.min(0, vyKeep);
            if (p.wall && p.ground) { /* walking into a wall kills that component */ const w = p.wall, d = p.vx * w.nx + p.vz * w.nz; if (d < 0) { p.vx -= d * w.nx; p.vz -= d * w.nz; } }
            if (p.wall && !p.ground) { const w = p.wall, d = p.vx * w.nx + p.vz * w.nz; if (d < 0 && s.kind !== 'ledge') { p.vx -= d * w.nx * .0; } }
            // pit / lava / void
            const gf = Wd.groundFn(p.x, p.z);
            for (const hz of s.hazardList) if (p.x > hz.x - hz.w / 2 && p.x < hz.x + hz.w / 2 && p.z > hz.z - hz.d / 2 && p.z < hz.z + hz.d / 2 && p.y < .55) {
                if (!powerOn('shield') && s.hurtT <= 0) { say(hz.kind === 'water' ? 'Water!' : 'Lava!', 80); hurt(hz.kind === 'water' ? 1 : 2, 0, 1); if (s.kind !== 'dead') respawnSafe(); }
                break;
            }
            if (p.y < -3.2 && gf === -10) { say('Lava!', 80); hurt(2, 0, 1); respawnSafe(); }
            else if (p.y < -25) { say('Fell off!', 80); s.health -= 2; if (s.health <= 0) { s.lives--; s.health = C.health; if (s.lives <= 0) s.status = 'lose'; } respawnSafe(); }
            /* trampolines: land on the pad and you fly */
            for (const q of s.padList) if (Math.abs(p.x - q.x) < q.r && Math.abs(p.z - q.z) < q.r && p.y <= q.y + .45 && p.y >= q.y - .6 && p.vy <= 0) { p.vy = q.power; p.y = q.y + .05; s.kind = 'air'; p.ground = false; s.jumpKind = 'tramp'; s.powerJumped = true; startAnim('jump', { hold: true }); say('Boing!', 40); }
            if (p.ground && Math.abs(p.x) < Wd.half - 2 && gf === 0 && p.floor >= -.01 && (!p.wall) && s.t % 1 < dt) { const near2 = grid.near(p.x, p.z, 2); if (p.floor === 0 || near2.length === 0 || true) { s.safe.x = p.x; s.safe.z = p.z; s.safeY = p.floor; } }
            /* --- collectibles, enemies, stars --- */
            if (powerOn('magnet')) for (const c of s.coinList) if (!c.got) { const d = Math.hypot(c.x - p.x, c.z - p.z); if (d < 6 && d > .05) { c.x += (p.x - c.x) / d * 6 * dt; c.z += (p.z - c.z) / d * 6 * dt; c.y += ((p.y + .8) - c.y) / d * 3 * dt; } }
            for (const c of s.coinList) if (!c.got && Math.abs(c.x - p.x) < 1 && Math.abs(c.z - p.z) < 1 && c.y > p.y - .6 && c.y < p.y + p.h + .5) { c.got = true; s.coins += powerOn('coins2') ? 2 : 1; addScore(powerOn('coins2') ? 20 : 10); if (s.coins >= 50) { const st = s.starList.find(q => q.id === 'coins'); if (!st.got) { st.show = true; st.x = p.x + 1.5 * Math.sin(p.yaw); st.z = p.z + 1.5 * Math.cos(p.yaw); st.y = p.y + .8; say('A star appeared!', 120); } } }
            for (const c of s.redList) if (!c.got && Math.abs(c.x - p.x) < 1.1 && Math.abs(c.z - p.z) < 1.1 && c.y > p.y - .7 && c.y < p.y + p.h + .6) { c.got = true; s.reds++; addScore(50); s.coins += 2; say('Red coin ' + s.reds + '/8', 60); if (s.reds >= 8) { const st = s.starList.find(q => q.id === 'reds'); if (!st.got) { st.show = true; st.x = p.x + 1.5 * Math.sin(p.yaw); st.z = p.z + 1.5 * Math.cos(p.yaw); st.y = p.y + .8; say('A star appeared!', 120); } } }
            for (const st of s.starList) if (st.show && !st.got && Math.hypot(st.x - p.x, st.z - p.z) < 1.2 && Math.abs(st.y - (p.y + .8)) < 1.6) starGet(st.id);
            /* tools on the ground: a gun arms you, a trampoline is placed as a pad */
            for (const q of s.toolList) if (!q.got && Math.hypot(q.x - p.x, q.z - p.z) < 1.3 && Math.abs(q.y + .5 - (p.y + .7)) < 1.6) {
                q.got = true; const T = SB.toolInfo(q.tool); s.weapon = { id: T.id, ammo: T.ammo, cd: 0, info: T };
                act.held = { kind: T.id === 'rifle' ? 'rifle' : T.id === 'shotgun' ? 'shotgun' : 'pistol', col: [52, 54, 60] };
                say(T.name + '! Press X to shoot.', 170);
            }
            /* power-up objects: the ability is whatever was assigned to the object in the editor */
            for (const q of s.powerList) if (!q.got && Math.hypot(q.x - p.x, q.z - p.z) < 1.3 && Math.abs(q.y + .8 - (p.y + .8)) < 1.7) {
                q.got = true; const W = SB.powerInfo(q.power);
                if (W.secs > 0) { s.power = { id: W.id, t: W.secs, info: W }; say(W.name + '!', 130); }
                else { if (W.id === 'life') s.lives++; say(W.name + '!', 130); }
            }
            /* bullets from a picked-up gun */
            for (const b of s.pShots) {
                b.t -= dt; b.x += b.vx * dt; b.y += b.vy * dt; b.z += b.vz * dt; b.vy -= 1.2 * dt;
                for (const e of s.en) if (!e.dead && Math.hypot(e.x - b.x, e.z - b.z) < 1.0 && Math.abs((e.y + .6) - b.y) < 1.3) { killEn(e, 'shot'); if (b.splash) for (const e2 of s.en) if (!e2.dead && e2 !== e && Math.hypot(e2.x - b.x, e2.z - b.z) < b.splash) killEn(e2, 'shot'); b.t = 0; break; }
                if (b.t > 0) for (const bb of grid.near(b.x, b.z, 2)) if (bb.crate && !bb.broken && b.x > bb.x0 && b.x < bb.x1 && b.z > bb.z0 && b.z < bb.z1 && b.y > bb.y0 && b.y < bb.y1) { breakCrate(bb); b.t = 0; break; }
            }
            s.pShots = s.pShots.filter(b => b.t > 0);
            npcs(dt);
            if (!powerOn('freeze')) enemies(dt);
            /* camera: Lakitu-style chase; Left/Right alone swings it */
            const still = mag === 0 || (ax !== 0 && fw === 0 && sp < .5); if (ax !== 0 && fw === 0 && sp < .5) cam.yaw += ax * 2.2 * dt;
            else if (sp > 1 && fw > 0 && s.kind !== 'ledge') { const hy = Math.atan2(p.vx, p.vz); cam.yaw += clamp(angDiff(cam.yaw, hy), -1.7 * dt, 1.7 * dt) * clamp(sp / 8, .3, 1); }
            const tx = p.x, ty = p.y + 1.3, tz = p.z; let dist = 7.4; const cx = tx - Math.sin(cam.yaw) * dist, cz = tz - Math.cos(cam.yaw) * dist, cy2 = ty + 2.6 + Math.max(0, (p.y - (p.floor || 0)) * .15);
            let dd = 1; for (let i = 1; i <= 8; i++) { const t = i / 8, px = tx + (cx - tx) * t, py = ty + (cy2 - ty) * t, pz = tz + (cz - tz) * t; if (grid.blocked(tx, ty, tz, px, py, pz, .6)) { dd = Math.max(.25, (i - 1) / 8); break; } }
            const gx = tx + (cx - tx) * dd, gy = ty + (cy2 - ty) * dd, gz = tz + (cz - tz) * dd; cam.x += (gx - cam.x) * .25; cam.y += (gy - cam.y) * .25; cam.z += (gz - cam.z) * .25; cam.pitch = -Math.atan2(cam.y - ty, Math.hypot(cam.x - tx, cam.z - tz)); cam.yawView = Math.atan2(tx - cam.x, tz - cam.z);
            /* animate */
            act.x = p.x; act.y = p.y; act.z = p.z; act.floor = p.floor; const speed = Math.hypot(p.vx, p.vz); act.crouch = s.kind === 'crouch' ? 1 : 0; act.sneak = false;
            const anyClip = act.layers.some(l => !l.idle && l.mask === 'full' && !l.done);
            if (p.ground && !['pound', 'poundland', 'slide', 'ledge', 'climb', 'dead', 'hurt'].includes(s.kind)) { for (const l of act.layers) if (!l.idle && l.mask === 'full' && l.hold && !l.stopping && ['jump', 'double_jump', 'triple_jump', 'long_jump', 'backflip', 'side_flip', 'wall_slide', 'wall_kick', 'dive'].includes(l.name)) { act.stop(l.name, .06); } }
            if (s.kind === 'skid' && !act.playing('skid')) act.play('skid', { loop: true, mask: 'full' }); else if (s.kind !== 'skid' && act.playing('skid')) act.stop('skid', .1);
            if (!p.ground && !anyClip && s.kind === 'air' && p.vy < -4 && !act.playing('fall_flail')) act.play('fall_flail', { loop: true, mask: 'full' }); else if ((p.ground || p.vy > -1) && act.playing('fall_flail')) act.stop('fall_flail', .1);
            if (s.kind === 'dive' || s.jumpKind === 'dive') { /* dive landing */ }
            act.yaw = p.yaw; act.update(dt, { speed: p.ground ? speed : 0, grounded: p.ground || anyClip, vy: p.vy, yaw: p.yaw, mood: s.hurtT > 0 ? 'scared' : 'happy', energy: 1, ctx: 'bored' });
            s.speed = speed;
        };
        const landed = () => { s.powerJumped = false; const jk = s.jumpKind; if (jk === 'dive') { s.kind = 'slide'; s.kt = .7; startAnim('belly_slide', { hold: true }); } else { if (jk && jk !== 'long' && jk !== 'back' && jk !== 'side' && jk !== 'kick' && jk !== 'fall' && jk !== 'ledge') s.chainT = P.chainWindow + .12 * (jk === 'triple' ? 0 : 1); if (jk === 'long' || jk === 'back' || jk === 'side') s.chain = 0; if (jk === 'triple') { s.chain = 0; s.chainT = 0; } if (jk !== 'fall' || true) act.play('land', { mask: 'full', speed: 1.3, replace: true }); s.kind = 'idle'; } s.jumpKind = null; };
        const respawnSafe = () => { p.x = s.safe.x; p.z = s.safe.z; p.y = (s.safeY || 0) + .1; p.vx = p.vz = 0; p.vy = 0; s.kind = 'idle'; s.jumpKind = null; act.layers = []; s.hurtT = Math.max(s.hurtT, 1); };
        const killEn = (e, how) => {
            if (!e || e.dead) return;
            const I = e.info || SB.enemyInfo('walker');
            if (how === 'stomp' && !I.stomp) { p.vy = P.stompBounce * .7; if (s.hurtT <= 0) hurt(1, p.x - e.x, p.z - e.z); return; }
            if (how === 'punch' && !I.punch) return;
            e.dead = 1; e.sq = 1; s.stomps++; addScore(100); s.coins++; s.coinList.push({ x: e.x, y: e.y + .8, z: e.z, got: false, id: s.coinList.length });
        };
        const breakCrate = b => { if (b.broken) return; b.broken = true; b.ghost = true; b.hide = true; s.crates++; for (let i = 0; i < 3; i++) s.coinList.push({ x: (b.x0 + b.x1) / 2 + (i - 1) * .6, y: b.y1 + .6, z: (b.z0 + b.z1) / 2, got: false, id: s.coinList.length }); addScore(30); };
        const kingHit = how => { const k = s.king; if (k.dead || k.inv > 0) return; if (Math.hypot(k.x - p.x, k.z - p.z) < 3.8 && (how === 'pound' || how === 'stomp')) { k.hp--; k.inv = 1.2; k.sq = 1; s.shake = 16; say('King Walker hit! ' + k.hp + ' left', 80); if (k.hp <= 0) { k.dead = 1; const st = s.starList.find(q => q.id === 'king'); st.show = true; st.x = k.x; st.z = k.z; st.y = 1.6; say('A star appeared!', 120); } } };
        const punch = () => {
            const fx = Math.sin(p.yaw), fz = Math.cos(p.yaw);
            /* holding a gun: X fires instead of punching */
            if (s.weapon && s.weapon.ammo > 0 && s.weapon.cd <= 0) {
                const T = s.weapon.info, n = T.pellets || 1; s.weapon.ammo--; s.weapon.cd = T.rate; s.pc = Math.max(s.pc, T.rate); s.shake = Math.max(s.shake, 3);
                for (let i = 0; i < n; i++) { const a = p.yaw + (n > 1 ? (i / (n - 1) - .5) * (T.spread || .2) * 2 : 0); s.pShots.push({ x: p.x + fx * .6, y: p.y + .95, z: p.z + fz * .6, vx: Math.sin(a) * T.spd, vy: 0, vz: Math.cos(a) * T.spd, t: 1.7, dmg: T.dmg || 1, splash: T.splash || 0 }); }
                if (s.weapon.ammo <= 0) { say('Out of ammo', 90); s.weapon = null; act.held = null; }
                return;
            }
            p.vx += fx * 2.5; p.vz += fz * 2.5; for (const e of s.en) if (!e.dead && Math.hypot(e.x - (p.x + fx * .8), e.z - (p.z + fz * .8)) < P.punchReach && Math.abs(e.y - p.y) < 1.4) killEn(e, 'punch'); for (const b of grid.near(p.x + fx, p.z + fz, 2)) if (b.crate && !b.broken) { const cx = (b.x0 + b.x1) / 2, cz = (b.z0 + b.z1) / 2; if (Math.hypot(cx - (p.x + fx * .9), cz - (p.z + fz * .9)) < 1.6 && p.y < b.y1) breakCrate(b); } };
        const enemies = dt => {
            for (const e of s.en) {
                if (e.dead) { e.sq = Math.max(0, e.sq - dt * .8); continue; }
                const I = e.info, d = Math.hypot(p.x - e.x, p.z - e.z), see = d < (I.air ? 14 : 11) && s.kind !== 'dead';
                e.ph += dt; e.cd = Math.max(0, e.cd - dt); e.inv = Math.max(0, e.inv - dt);
                if (see) e.st = 'chase'; else if (e.st === 'chase' && d > (I.shoot ? 22 : 16)) e.st = 'patrol';
                let tx = e.hx, tz = e.hz, spd = I.speed;
                if (e.st === 'chase') {
                    if (I.shoot) { const want = 7, k2 = d < want - 1.5 ? -1 : d > want + 2.5 ? 1 : 0; tx = e.x + (p.x - e.x) * .4 * k2; tz = e.z + (p.z - e.z) * .4 * k2; spd = I.chase * .6; }
                    else { tx = p.x; tz = p.z; spd = I.chase; }
                } else { e.t -= dt; if (e.t <= 0) { e.t = 2 + r() * 3; e.gx = e.hx + (r() - .5) * 8; e.gz = e.hz + (r() - .5) * 8; } tx = e.gx == null ? e.hx : e.gx; tz = e.gz == null ? e.hz : e.gz; }
                /* abilities */
                if (I.dash) {
                    if (e.wind > 0) { e.wind -= dt; spd = 0; if (e.wind <= 0) e.dash = .55; }
                    else if (e.dash > 0) {
                        e.dash -= dt; spd = 0; const step = 11 * dt, nx = e.x + e.dx * step, nz = e.z + e.dz * step;
                        let hit = false; for (const b of grid.near(nx, nz, 1.4)) if (!b.ghost && !b.ramp && b.y1 > e.y + .5 && b.y0 < e.y + 1 && nx > b.x0 - .45 && nx < b.x1 + .45 && nz > b.z0 - .45 && nz < b.z1 + .45) { hit = true; break; }
                        if (!hit && Wd.groundFn(nx, nz) >= -1) { e.x = nx; e.z = nz; e.yaw = Math.atan2(e.dx, e.dz); } else e.dash = 0;
                        if (e.dash <= 0) e.cd = 1.1;
                    } else if (see && d < 9 && d > 1.8 && e.cd <= 0) { e.wind = .55; e.dx = (p.x - e.x) / (d || 1); e.dz = (p.z - e.z) / (d || 1); e.cd = 2.4; }
                }
                if (I.shoot && see && e.cd <= 0 && d < 16) {
                    e.cd = 2.3; const dx = p.x - e.x, dz = p.z - e.z, l = Math.hypot(dx, dz) || 1;
                    s.shots.push({ x: e.x + dx / l * .5, y: e.y + .7, z: e.z + dz / l * .5, vx: dx / l * 6.4, vy: .9, vz: dz / l * 6.4, t: 3 }); e.yaw = Math.atan2(dx, dz);
                }
                if (I.hop && e.vy === 0 && e.y <= N3.floorAt(grid.near(e.x, e.z, 2), { x: e.x, z: e.z, r: .4, groundFn: Wd.groundFn }, e.y + .6) + .02 && e.cd <= 0 && see) { e.vy = 6.6; e.cd = 1.3; }
                /* move (dashing chargers and winding-up ones are handled above) */
                if (spd > 0) {
                    const dx = tx - e.x, dz = tz - e.z, l = Math.hypot(dx, dz);
                    if (l > .3) {
                        const nx = e.x + dx / l * spd * dt, nz = e.z + dz / l * spd * dt;
                        let blocked = false; for (const b of grid.near(nx, nz, 2)) if (!b.ghost && !b.ramp && b.y1 > e.y + .5 && b.y0 < e.y + 1 && nx > b.x0 - .45 && nx < b.x1 + .45 && nz > b.z0 - .45 && nz < b.z1 + .45) { blocked = true; break; }
                        if (!blocked && Wd.groundFn(nx, nz) >= -1) { e.x = nx; e.z = nz; e.yaw = Math.atan2(dx, dz); } else e.t = 0;
                    }
                }
                /* height: flyers hover, hoppers arc, the rest sit on the floor */
                if (I.air) { const g2 = N3.floorAt(grid.near(e.x, e.z, 2), { x: e.x, z: e.z, r: .4, groundFn: Wd.groundFn }, 60); e.y = g2 + 1.25 + Math.sin(e.ph * 2.1) * .3; }
                else if (I.hop) { e.vy -= P.gRelease * .62 * dt; e.y += e.vy * dt; const fl2 = N3.floorAt(grid.near(e.x, e.z, 2), { x: e.x, z: e.z, r: .4, groundFn: Wd.groundFn }, e.y + .8); if (e.y <= fl2) { e.y = fl2; e.vy = 0; } }
                else e.y = N3.floorAt(grid.near(e.x, e.z, 2), { x: e.x, z: e.z, r: .4, groundFn: Wd.groundFn }, e.y + .6);
                /* contact: stomp from above (unless the shell is spiked or it hovers), otherwise damage */
                const dh = Math.hypot(p.x - e.x, p.z - e.z);
                if (dh < (I.air ? 1.05 : .95) && s.kind !== 'dead' && Math.abs((p.y + .8) - (e.y + .5)) < 1.5) {
                    const above = p.y > e.y + (I.air ? 1.1 : .55) && p.vy < 0.5, attacking = s.kind === 'pound' || s.kind === 'slide' || (s.jumpKind === 'dive' && !p.ground);
                    if (attacking) killEn(e, s.kind === 'pound' ? 'pound' : 'dive');
                    else if (above && I.stomp) { killEn(e, 'stomp'); p.vy = P.stompBounce; if (s.kind === 'pound') s.kind = 'air'; s.jumpKind = 'single'; startAnim('jump', { hold: true }); }
                    else if (above && !I.stomp) { p.vy = P.stompBounce * .7; if (s.hurtT <= 0) hurt(1, p.x - e.x, p.z - e.z); }
                    else if (s.hurtT <= 0) hurt(e.dash > 0 ? 2 : 1, p.x - e.x, p.z - e.z);
                }
            }
            /* spitter shots */
            for (const b of s.shots) {
                b.t -= dt; b.x += b.vx * dt; b.y += b.vy * dt; b.z += b.vz * dt; b.vy -= 2.4 * dt;
                if (b.t > 0 && Math.hypot(b.x - p.x, b.z - p.z) < .6 && Math.abs(b.y - (p.y + .8)) < 1.0) { b.t = 0; if (s.hurtT <= 0) hurt(1, b.x - p.x, b.z - p.z); }
            }
            s.shots = s.shots.filter(b => b.t > 0);
            const k = s.king; if (!k.dead) {
                k.inv = Math.max(0, k.inv - dt); const d = Math.hypot(p.x - k.x, p.z - k.z), spd = d < 20 ? 2.4 : 0; k.sq = Math.max(0, k.sq - dt);
                if (d < 20 && d > 2.2) { k.x += (p.x - k.x) / d * spd * dt; k.z += (p.z - k.z) / d * spd * dt; k.yaw = Math.atan2(p.x - k.x, p.z - k.z); }
                k.y = N3.floorAt(grid.near(k.x, k.z, 3), { x: k.x, z: k.z, r: 1.2, groundFn: Wd.groundFn }, k.y + 1);
                if (d < 2.3 && p.y < k.y + 2.8 && s.hurtT <= 0 && s.kind !== 'dead') { if (p.y > k.y + 2.0 && p.vy < 0) { kingHit('stomp'); p.vy = 11; } else hurt(2, p.x - k.x, p.z - k.z); }
            }
        };
        /* people walk a small beat and talk when you come close */
        const npcs = dt => {
            for (const n of s.npcs) {
                const d = Math.hypot(p.x - n.x, p.z - n.z);
                if (d < 2.4 && s.kind !== 'dead') {
                    n.yaw = Math.atan2(p.x - n.x, p.z - n.z); n.spd = 0;
                    if (s.t - n.said > 5 && n.line) { n.said = s.t; say(n.name + ': ' + n.line, 170); }
                } else if (n.role === 'wander' || n.role === 'guard') {
                    const range = n.role === 'guard' ? 2.2 : 4.5;
                    n.t -= dt; if (n.t <= 0) { n.t = 2.4 + r() * 3; const a = r() * 6.283; n.gx = n.hx + Math.cos(a) * range; n.gz = n.hz + Math.sin(a) * range; }
                    const dx = n.gx - n.x, dz = n.gz - n.z, l = Math.hypot(dx, dz);
                    if (l > .35) { const spd = n.role === 'guard' ? .85 : 1.15; n.x += dx / l * spd * dt; n.z += dz / l * spd * dt; n.yaw = Math.atan2(dx, dz); n.spd = spd; } else n.spd = 0;
                } else n.spd = 0;
                n.y = N3.floorAt(grid.near(n.x, n.z, 2), { x: n.x, z: n.z, r: .35, groundFn: Wd.groundFn }, n.y + .6);
                n.act.x = n.x; n.act.y = n.y; n.act.z = n.z; n.act.yaw = n.yaw;
                n.act.update(dt, { speed: n.spd || 0, grounded: true, yaw: n.yaw, mood: 'happy', energy: 1, ctx: n.role === 'shop' ? 'onduty' : 'bored' });
            }
        };
        /* driving: the car has you in it and the walking controls are suspended */
        const driveStep = (k, dt) => {
            const c = s.drive, cam = s.cam, view = DR ? DR.view(s.driveCam) : { id: s.driveCam, first: s.driveCam !== 'chase' };
            s.hurtT = Math.max(0, s.hurtT - dt); s.msgT = Math.max(0, s.msgT - 1); s.shake = Math.max(0, s.shake - 1);
            if (s.power) { s.power.t -= dt; if (s.power.t <= 0) { s.power = null; say('Power-up over', 70); } }
            /* V swaps 3rd person / hood / bumper, exactly like the kart racer's camera row */
            const vNow = !!(k.v || k.V); if (vNow && !s._vWas) { const ids = ['chase', 'hood', 'bumper']; s.driveCam = ids[(ids.indexOf(s.driveCam) + 1) % ids.length]; say(s.driveCam === 'chase' ? '3rd person camera' : (s.driveCam === 'hood' ? '1st person: hood camera' : '1st person: bumper camera'), 90); }
            s._vWas = vNow;
            const gas = (k.ArrowUp ? 1 : 0) - (k.ArrowDown ? 1 : 0), steer = (k.ArrowRight ? 1 : 0) - (k.ArrowLeft ? 1 : 0);
            const preset = DR ? DR.preset(s.drivePreset) : { top3d: 1, accel3d: 1, handling3d: 1, boost: 1 };
            const maxV = c.st.speed * preset.top3d;
            if (gas > 0) c.v += c.st.accel * preset.accel3d * dt; else if (gas < 0) c.v -= (c.st.brake || 12) * dt; else c.v *= Math.max(0, 1 - 2.2 * dt);
            if (c.boost > 0) { c.boost = Math.max(0, c.boost - dt); c.v = Math.min(maxV * 1.35, c.v + c.st.accel * 1.5 * dt); }
            c.v = clamp(c.v, -maxV * .45, maxV);
            c.drift = c.drift || 0;
            const speedF = clamp(Math.abs(c.v) / Math.max(1, maxV), 0, 1), drifting = !!k.c && Math.abs(c.v) > 2.2 && !!steer;
            if (drifting) {
                c.drift = Math.min(1.5, c.drift + dt * 1.7 * (preset.drift || 1));
                c.yaw += steer * (c.st.handling || 1.8) * preset.handling3d * 1.3 * dt * (.5 + speedF * .5) * Math.sign(c.v);
                c.v *= 1 - .22 * dt;
            } else {
                if (c.drift > .5) { c.boost = Math.max(c.boost || 0, (.3 + c.drift * .8) * (preset.boost || 1)); say('MINI-TURBO!', 40); }
                c.drift = 0;
                if (steer && Math.abs(c.v) > .35) c.yaw += steer * (c.st.handling || 1.8) * preset.handling3d * dt * clamp(Math.abs(c.v) / 6, .3, 1) * Math.sign(c.v);
            }
            const nx = c.x + Math.sin(c.yaw) * c.v * dt, nz = c.z + Math.cos(c.yaw) * c.v * dt;
            let blocked = false; for (const b of grid.near(nx, nz, 2)) if (!b.ghost && !b.ramp && b.y1 > c.y + .6 && nx > b.x0 - .9 && nx < b.x1 + .9 && nz > b.z0 - .9 && nz < b.z1 + .9) { blocked = true; break; }
            if (!blocked && Math.abs(nx) < Wd.half - 2 && Math.abs(nz) < Wd.half - 2) { c.x = nx; c.z = nz; } else { c.v *= -.2; s.shake = Math.max(s.shake, 5); }
            c.y = N3.floorAt(grid.near(c.x, c.z, 2), { x: c.x, z: c.z, r: 1, groundFn: Wd.groundFn }, c.y + 1);
            p.x = c.x; p.z = c.z; p.y = c.y + .05; p.vx = p.vz = 0; p.vy = 0; p.ground = true; p.yaw = c.yaw; p.floor = c.y;
            for (const e of s.en) if (!e.dead && Math.hypot(e.x - c.x, e.z - c.z) < 1.7 && Math.abs(c.v) > 2.5) { killEn(e, 'car'); say('Ran over the ' + e.info.name.toLowerCase() + '!', 60); }
            if (edge(k, 'x')) { s.drive = null; const ox = Math.cos(c.yaw) * 2.3, oz = -Math.sin(c.yaw) * 2.3; p.x = c.x + ox; p.z = c.z + oz; p.y = c.y + .2; p.vx = p.vz = p.vy = 0; p.ground = true; say('Out of the ' + c.st.name.toLowerCase() + '.', 120); return; }
            if (view.first) {
                const eye = s.driveCam === 'bumper' ? .62 : 1.12, ahead = s.driveCam === 'bumper' ? 1.4 : .45;
                cam.x = c.x + Math.sin(c.yaw) * ahead; cam.z = c.z + Math.cos(c.yaw) * ahead; cam.y = c.y + eye;
                cam.yaw = c.yaw; cam.yawView = c.yaw; cam.pitch = -.045;
            } else {
                cam.yaw += clamp(angDiff(cam.yaw, c.yaw), -2.2 * dt, 2.2 * dt) * clamp(Math.abs(c.v) / 6, .25, 1);
                const tx = p.x, ty = p.y + 1.4, tz = p.z, dist = (c.st.l || 3.6) + 4.5;
                const cx = tx - Math.sin(cam.yaw) * dist, cz = tz - Math.cos(cam.yaw) * dist, cy2 = ty + 3;
                let dd = 1; for (let i = 1; i <= 8; i++) { const t = i / 8, px = tx + (cx - tx) * t, py = ty + (cy2 - ty) * t, pz = tz + (cz - tz) * t; if (grid.blocked(tx, ty, tz, px, py, pz, .6)) { dd = Math.max(.3, (i - 1) / 8); break; } }
                const gx = tx + (cx - tx) * dd, gy = ty + (cy2 - ty) * dd, gz = tz + (cz - tz) * dd;
                cam.x += (gx - cam.x) * .3; cam.y += (gy - cam.y) * .3; cam.z += (gz - cam.z) * .3;
                cam.pitch = -Math.atan2(cam.y - ty, Math.hypot(cam.x - tx, cam.z - tz)); cam.yawView = Math.atan2(tx - cam.x, tz - cam.z);
            }
        };
        /* ---- drawing ---- */
        const R = N3.create(W, H); R.fx = true; R.sun = true; let spin = 0;
        /* building facades: uploaded pictures (cfg.facades) win, then the procedural skin, cached per key */
        const facadeCache = {};
        const facadeOf = key => facadeCache[key] || (facadeCache[key] = (C.facades && C.facades[key] && C.facades[key].w) ? C.facades[key] : F ? F.texture(key || 'plain') : { w: 2, h: 2, data: [150, 140, 130, 255, 150, 140, 130, 255, 150, 140, 130, 255, 150, 140, 130, 255] });
        /* posters and roofs: uploaded posters (cfg.posters) win, then the procedural design */
        const roofCache = {}, posterCache = {};
        const roofOf = key => roofCache[key] || (roofCache[key] = (C.roofs && C.roofs[key] && C.roofs[key].w) ? C.roofs[key] : F ? F.roofTex(key) : facadeOf('plain'));
        const posterOf = key => posterCache[key] || (posterCache[key] = (C.posters && C.posters[key] && C.posters[key].w) ? C.posters[key] : F ? F.posterTex(key) : facadeOf('plain'));
        const drawGoomba = (e, sc) => { const y = e.y, sq = 1 - e.sq * .7, mat = [Math.cos(e.yaw), 0, Math.sin(e.yaw), 0, 1, 0, -Math.sin(e.yaw), 0, Math.cos(e.yaw)]; const I = [1, 0, 0, 0, 1, 0, 0, 0, 1]; An.ellipsoid(R, I, [e.x, y + .55 * sc * sq, e.z], .55 * sc, .5 * sc * sq, .55 * sc, [150, 95, 55], 4, 8); An.ellipsoid(R, I, [e.x, y + .18 * sc, e.z], .4 * sc, .2 * sc * sq, .42 * sc, [240, 210, 170], 3, 7); const fx = Math.sin(e.yaw), fz = Math.cos(e.yaw), rx = Math.cos(e.yaw), rz = -Math.sin(e.yaw); const ph = Math.sin(s.t * 9 + e.id) * .25; for (const sd of [-1, 1]) { An.ellipsoid(R, I, [e.x + rx * sd * .28 * sc + fx * ph * sd * sc * .5, y + .08 * sc, e.z + rz * sd * .28 * sc + fz * ph * sd * sc * .5], .17 * sc, .09 * sc, .27 * sc, [60, 36, 24], 3, 6); if (e.sq < .6) { An.ellipsoid(R, I, [e.x + rx * sd * .2 * sc + fx * .44 * sc, y + .66 * sc * sq, e.z + rz * sd * .2 * sc + fz * .44 * sc], .11 * sc, .14 * sc, .05 * sc, [250, 250, 250], 2, 6); An.ellipsoid(R, I, [e.x + rx * sd * .2 * sc + fx * .49 * sc, y + .66 * sc * sq, e.z + rz * sd * .2 * sc + fz * .49 * sc], .045 * sc, .07 * sc, .03 * sc, [20, 20, 24], 2, 5); R.limb([e.x + rx * sd * .32 * sc + fx * .46 * sc, y + .86 * sc * sq, e.z + rz * sd * .32 * sc + fz * .46 * sc], [e.x + rx * sd * .06 * sc + fx * .5 * sc, y + .79 * sc * sq, e.z + rz * sd * .06 * sc + fz * .5 * sc], .03 * sc, .03 * sc, [40, 24, 16], 3, false); } } };
        /* per-type look: the walker keeps the classic goomba shape, the others read at a glance */
        const drawEnemy = (e, sc) => {
            const I = e.info || SB.enemyInfo('walker');
            /* a block-built enemy replaces the procedural model but keeps the same movement and hit rules */
            const custom = (C.enemyModels && C.enemyModels[I.id]) || C.enemyModel;
            if (custom && Sp && Sp.draw) {
                const ea = { x: e.x, y: e.y, z: e.z, yaw: e.yaw || 0, speed: e.dash > 0 ? 4 : (I.air ? 1.3 : 1.6), grounded: !I.air, t: s.t, phase: (e.t || s.t) * 4, style: { model: custom } };
                Sp.draw(R, ea, { scale: I.scale || sc || 1, lod: 0 });
                return;
            }
            if (I.id === 'walker') return drawGoomba(e, sc);
            const y = e.y, sq = 1 - e.sq * .7, I3 = [1, 0, 0, 0, 1, 0, 0, 0, 1], fx = Math.sin(e.yaw), fz = Math.cos(e.yaw), rx = Math.cos(e.yaw), rz = -Math.sin(e.yaw);
            An.ellipsoid(R, I3, [e.x, y + .55 * sc * sq, e.z], .55 * sc, .5 * sc * sq, .55 * sc, I.body, 4, 8);
            An.ellipsoid(R, I3, [e.x, y + .18 * sc, e.z], .4 * sc, .2 * sc * sq, .42 * sc, I.feet, 3, 7);
            const ph = Math.sin(s.t * 9 + e.id) * .25;
            for (const sd of [-1, 1]) An.ellipsoid(R, I3, [e.x + rx * sd * .28 * sc + fx * ph * sd * sc * .5, y + .08 * sc, e.z + rz * sd * .28 * sc + fz * ph * sd * sc * .5], .17 * sc, .09 * sc, .27 * sc, I.air ? I.body : [60, 36, 24], 3, 6);
            if (e.sq < .6) for (const sd of [-1, 1]) {
                An.ellipsoid(R, I3, [e.x + rx * sd * .2 * sc + fx * .44 * sc, y + .66 * sc * sq, e.z + rz * sd * .2 * sc + fz * .44 * sc], .11 * sc, .14 * sc, .05 * sc, [250, 250, 250], 2, 6);
                An.ellipsoid(R, I3, [e.x + rx * sd * .2 * sc + fx * .49 * sc, y + .66 * sc * sq, e.z + rz * sd * .2 * sc + fz * .49 * sc], .045 * sc, .07 * sc, .03 * sc, [20, 20, 24], 2, 5);
            }
            if (I.air) { const flap = Math.sin(s.t * 16 + e.ph) * .18; for (const sd of [-1, 1]) An.ellipsoid(R, I3, [e.x + rx * sd * .62 * sc, y + .7 * sc + flap * sd, e.z + rz * sd * .62 * sc], .34 * sc, .05 * sc, .22 * sc, [228, 238, 255], 2, 6); }
            if (I.spikes) for (let i = 0; i < 6; i++) { const a = i / 6 * 6.283 + e.ph * .2; R.prism(e.x + Math.cos(a) * .34 * sc, y + .8 * sc, e.z + Math.sin(a) * .34 * sc, .12 * sc, .34 * sc, 4, [214, 218, 228], .01); }
            if (I.dash) { R.prism(e.x + fx * .5 * sc, y + .5 * sc, e.z + fz * .5 * sc, .14 * sc, .36 * sc, 4, [250, 236, 200], .01); if (e.wind > 0) R.box(e.x, y + 1.7 * sc, e.z, .18, .18, .18, [255, 90, 60]); }
            if (I.shoot) R.limb([e.x + fx * .3 * sc, y + .55 * sc, e.z + fz * .3 * sc], [e.x + fx * .82 * sc, y + .58 * sc, e.z + fz * .82 * sc], .1 * sc, .07 * sc, [90, 60, 110], 4);
        };
        const star = (x, y, z, sz, col) => { const a = spin, pts = [], rr = [sz, sz * .45]; for (let i = 0; i < 10; i++) { const t = i / 10 * Math.PI * 2 + a; pts.push([x + Math.cos(t) * rr[i & 1], y + Math.sin(t) * rr[i & 1], z]); } const d = .18 * sz, cF = [x, y, z - d], cB = [x, y, z + d]; for (let i = 0; i < 10; i++) { const q = pts[i], w = pts[(i + 1) % 10]; R.tri(cF, q, w, col); R.tri(cB, w, q, N3.shade(col, .85)); } };
        const rot = (cx, cz, yaw, f) => f; // placeholder (stars face camera by yawing the axes below)
        s.draw = g => {
            spin += .05; const cam = s.cam, sh = s.shake > 0 ? (Math.random() - .5) * .12 : 0;
            /* a project level brings its own sky and ground (the same colours the world3d header packs) */
            const custom = !!(C.level3d && C.level3d.objs && C.level3d.objs.length), gh = custom ? Math.max(45, Wd.half || 45) : 45;
            const sky = custom && Array.isArray(C.level3d.sky) && C.level3d.sky.length > 1 ? C.level3d.sky : [[70, 140, 235], [200, 225, 245]];
            const ground = custom && Array.isArray(C.level3d.ground) ? C.level3d.ground : [92, 170, 78];
            R.begin({ x: cam.x + sh, y: cam.y + sh, z: cam.z, yaw: cam.yawView, pitch: cam.pitch, fov: 1.1 }, { top: sky[0], bottom: sky[1], fog: sky[1], fogNear: 45, fogFar: 140, ambient: .46 });
            if (custom) R.floor(-gh, -gh, gh, gh, 0, ground, ground.map(v => Math.max(0, v - 10)), 5);
            else {
                // water / lava below; the ground is four pieces so it cannot cover the lava
                const PT = SB.PIT;
                R.floor(-110, -110, 110, 110, -14, [30, 90, 170], [26, 84, 160], 20);
                R.floor(PT.x0, PT.z0, PT.x1, PT.z1, -4.5, [255, 86, 16], [255, 154, 34], 3);
                for (let i = 0; i < 9; i++) { const bx = PT.x0 + 2 + (i * 3.3) % (PT.x1 - PT.x0 - 4), bz = PT.z0 + 4 + (i * 7.1) % (PT.z1 - PT.z0 - 8) + Math.sin(s.t * 1.8 + i) * 1.4; R.sphere(bx, -4.22, bz, .32 + (i % 3) * .1, [255, 210, 70], 3, 6); }
                R.floor(-45, -45, 45, PT.z0, 0, [92, 170, 78], [84, 160, 70], 5);
                R.floor(-45, PT.z1, 45, 45, 0, [92, 170, 78], [84, 160, 70], 5);
                R.floor(-45, PT.z0, PT.x0, PT.z1, 0, [92, 170, 78], [84, 160, 70], 5);
                R.floor(PT.x1, PT.z0, 45, PT.z1, 0, [92, 170, 78], [84, 160, 70], 5);
                // island edge skirt
                for (const [x0, z0, x1, z1] of [[-45, -45, 45, -45], [-45, 45, 45, 45], [-45, -45, -45, 45], [45, -45, 45, 45]]) R.quad([x0, 0, z0], [x1, 0, z1], [x1, -14, z1], [x0, -14, z0], [120, 90, 60]);
                // pit walls
                R.quad([12, 0, -10], [42, 0, -10], [42, -4.5, -10], [12, -4.5, -10], [110, 80, 60]); R.quad([12, 0, -42], [12, 0, -10], [12, -4.5, -10], [12, -4.5, -42], [120, 86, 60]); R.quad([42, 0, -42], [42, 0, -10], [42, -4.5, -10], [42, -4.5, -42], [120, 86, 60]); R.quad([12, 0, -42], [42, 0, -42], [42, -4.5, -42], [12, -4.5, -42], [100, 72, 52]);
            }
            const lim = 70;
            for (const hz of s.hazardList) {
                const water = hz.kind === 'water', c1 = water ? [38, 112, 210] : [242, 82, 18], c2 = water ? [80, 170, 240] : [255, 170, 40];
                const x0 = hz.x - hz.w / 2, x1 = hz.x + hz.w / 2, z0 = hz.z - hz.d / 2, z1 = hz.z + hz.d / 2;
                R.quad([x0, .035, z0], [x0, .035, z1], [x1, .035, z1], [x1, .035, z0], c1);
                for (let i = 0; i < 5; i++) { const bx = x0 + 1 + (i * 2.7 + s.t * (water ? .5 : 1.2)) % Math.max(1, x1 - x0 - 2), bz = z0 + 1 + (i * 3.1) % Math.max(1, z1 - z0 - 2); R.quad([bx, .05, bz], [bx, .05, bz + .8], [bx + .8, .05, bz + .8], [bx + .8, .05, bz], c2); }
            }
            for (const b of Wd.S) {
                if (b.hide) continue; const cx = (b.x0 + b.x1) / 2, cz = (b.z0 + b.z1) / 2; if (Math.abs(cx - cam.x) > lim || Math.abs(cz - cam.z) > lim) continue;
                if (b.ramp) { N3.drawRamp(R, b, b.col); continue; }
                if (b.tree) { R.prism(cx, 0, cz, .42, 2.3, 6, [110, 76, 46], .34); R.prism(cx, 1.8, cz, 2, 3, 8, [44, 130, 56], .05); R.prism(cx, 3.4, cz, 1.4, 2.2, 8, [54, 150, 64], .05); continue; }
                if (b.building && F) {
                    const bw = b.x1 - b.x0, bd = b.z1 - b.z0, bh = b.y1 - b.y0;
                    R.texBox(cx, b.y0, cz, bw, bh, bd, facadeOf(b.facade), { col: b.col, top: b.top });
                    if (b.roof) { const rt = roofOf(b.roof), ry = b.y0 + bh + .02, u = Math.max(1, bw / 4) * rt.w, v = Math.max(1, bd / 4) * rt.h; R.texQuad([b.x0 + .05, ry, b.z1 - .05], [b.x1 - .05, ry, b.z1 - .05], [b.x1 - .05, ry, b.z0 + .05], [b.x0 + .05, ry, b.z0 + .05], rt, [[0, v], [u, v], [u, 0], [0, 0]], { light: 1 }); }
                    if (b.poster) {
                        const pt = posterOf(b.poster), pw = Math.min(2.2, Math.max(.9, bw * .55)), ph = Math.min(3, Math.max(1.1, bh * .45)), py = b.y0 + Math.min(1.1, bh * .22) + ph / 2, e = .06;
                        if (b.pface === 's') R.texQuad([cx - pw / 2, py - ph / 2, b.z1 + e], [cx + pw / 2, py - ph / 2, b.z1 + e], [cx + pw / 2, py + ph / 2, b.z1 + e], [cx - pw / 2, py + ph / 2, b.z1 + e], pt, null, { light: .96 });
                        else if (b.pface === 'n') R.texQuad([cx + pw / 2, py - ph / 2, b.z0 - e], [cx - pw / 2, py - ph / 2, b.z0 - e], [cx - pw / 2, py + ph / 2, b.z0 - e], [cx + pw / 2, py + ph / 2, b.z0 - e], pt, null, { light: .9 });
                        else if (b.pface === 'e') R.texQuad([b.x1 + e, py - ph / 2, cz + pw / 2], [b.x1 + e, py - ph / 2, cz - pw / 2], [b.x1 + e, py + ph / 2, cz - pw / 2], [b.x1 + e, py + ph / 2, cz + pw / 2], pt, null, { light: .93 });
                        else R.texQuad([b.x0 - e, py - ph / 2, cz - pw / 2], [b.x0 - e, py - ph / 2, cz + pw / 2], [b.x0 - e, py + ph / 2, cz + pw / 2], [b.x0 - e, py + ph / 2, cz - pw / 2], pt, null, { light: .87 });
                    }
                    continue;
                }
                const cols = [b.col, b.col, N3.shade(b.col, .85), N3.shade(b.col, .85), b.top || b.col, b.col]; R.box(cx, b.y0, cz, b.x1 - b.x0, b.y1 - b.y0, b.z1 - b.z0, b.col, 0, cols);
                if (b.crate) { R.box(cx, b.y0, cz, b.x1 - b.x0 + .02, .12, b.z1 - b.z0 + .02, [120, 80, 40]); R.box(cx, b.y1 - .12, cz, b.x1 - b.x0 + .02, .12, b.z1 - b.z0 + .02, [120, 80, 40]); }
            }
            for (const q of s.modelList) {
                if (Math.hypot(q.x - cam.x, q.z - cam.z) > lim) continue;
                if (!(Sp && Sp.draw)) continue;
                Sp.draw(R, { x: q.x, y: 0, z: q.z, yaw: q.yaw || 0, speed: 0, grounded: true, t: s.t, style: { model: q.model } }, { scale: q.scale || 1 });
            }
            for (const c of s.coinList) if (!c.got) { const a = spin + c.id; R.quad([c.x - Math.cos(a) * .3, c.y - .3, c.z - Math.sin(a) * .3], [c.x + Math.cos(a) * .3, c.y - .3, c.z + Math.sin(a) * .3], [c.x + Math.cos(a) * .3, c.y + .3, c.z + Math.sin(a) * .3], [c.x - Math.cos(a) * .3, c.y + .3, c.z - Math.sin(a) * .3], [250, 210, 50]); }
            for (const c of s.redList) if (!c.got) { const a = spin * 1.3 + c.id; R.quad([c.x - Math.cos(a) * .38, c.y - .38, c.z - Math.sin(a) * .38], [c.x + Math.cos(a) * .38, c.y - .38, c.z + Math.sin(a) * .38], [c.x + Math.cos(a) * .38, c.y + .38, c.z + Math.sin(a) * .38], [c.x - Math.cos(a) * .38, c.y + .38, c.z - Math.sin(a) * .38], [235, 50, 50]); }
            for (const e of s.en) { if (e.dead && e.sq <= 0) continue; if (Math.hypot(e.x - cam.x, e.z - cam.z) > 60) continue; R.shadow(e.x, e.y, e.z, (e.type === 'charger' ? .8 : .6) * (e.info.scale || 1), .35); drawEnemy(e, e.info.scale || 1); }
            for (const b of s.shots) R.sphere(b.x, b.y, b.z, .16, [200, 130, 235], 3, 6);
            if (!s.king.dead || s.king.sq > 0) { const k = s.king; R.shadow(k.x, k.y, k.z, 1.8, .4); drawGoomba({ x: k.x, z: k.z, y: k.y, yaw: k.yaw, sq: k.sq * .5, id: 3 }, 3); if (k.inv > 0 && ((s.t * 12) | 0) % 2) { /* flicker */ } }
            for (const st of s.starList) if (st.show && !st.got) { star(st.x, st.y + Math.sin(s.t * 3) * .15, st.z, .55, [255, 224, 60]); R.shadow(st.x, N3.floorAt(Wd.S, { x: st.x, z: st.z, r: .3, groundFn: Wd.groundFn }, st.y), st.z, .5, .25); }
            /* people, cars, tools and power-ups placed in the map */
            for (const n of s.npcs) if (Math.hypot(n.x - cam.x, n.z - cam.z) < 70) An.draw(R, n.act, { lod: 0 });
            for (const q of s.padList) { R.box(q.x, q.y + .07, q.z, q.r * 2, .12, q.r * 2, [36, 52, 82]); R.box(q.x, q.y + .18, q.z, q.r * 1.7, .1, q.r * 1.7, [70, 120, 200]); }
            for (const q of s.toolList) if (!q.got) { R.shadow(q.x, q.y, q.z, .35, .2); R.box(q.x, q.y + .45 + Math.sin(s.t * 2 + q.id) * .08, q.z, .55, .16, .16, [66, 70, 80], s.t * .8); R.box(q.x, q.y + .45, q.z, .12, .1, .12, [40, 40, 44]); }
            for (const q of s.powerList) if (!q.got) { const Wp = SB.powerInfo(q.power); R.shadow(q.x, q.y, q.z, .4, .2); R.box(q.x, q.y + .85 + Math.sin(s.t * 2.4 + q.id) * .12, q.z, .42, .42, .42, Wp.colour, s.t * 1.7); }
            for (const b of s.pShots) R.sphere(b.x, b.y, b.z, .12, [255, 226, 90], 3, 6);
            for (const car of s.cars) {
                if (s.drive === car && s.driveCam !== 'chase') continue;   /* the camera is inside this car */
                if (Math.hypot(car.x - cam.x, car.z - cam.z) > 80) continue;
                const st = car.st, col = car.col || st.body, cfx = Math.sin(car.yaw), cfz = Math.cos(car.yaw), crx = Math.cos(car.yaw), crz = -Math.sin(car.yaw);
                R.shadow(car.x, car.y, car.z, Math.max(st.w, st.l) * .45, .35);
                R.box(car.x, car.y + .32, car.z, st.w, st.h * .45, st.l, col, car.yaw);
                R.box(car.x, car.y + .32 + st.h * .5, car.z, st.w * .9, st.h * .5, st.l * .58, st.roof || col, car.yaw);
                if (st.sign) R.box(car.x, car.y + st.h + .12, car.z, .5, .18, .28, [40, 40, 44], car.yaw);
                if (st.lights && ((s.t * 4) | 0) % 2) R.box(car.x, car.y + st.h + .14, car.z, .7, .16, .3, [220, 50, 50], car.yaw);
                for (const sx of [-1, 1]) for (const fzr of [-1, 1]) { const wx = car.x + crx * sx * st.w * .52 + cfx * fzr * st.l * .3, wz = car.z + crz * sx * st.w * .52 + cfz * fzr * st.l * .3; R.prism(wx, car.y + .16, wz, .24, .32, 6, [28, 28, 32], .01); }
                R.box(car.x + cfx * st.l * .5, car.y + .48, car.z + cfz * st.l * .5, .28, .18, .2, [255, 240, 190], car.yaw);
            }
            if (s.power) R.sphere(p.x, p.y + 2.1, p.z, .18, s.power.info.colour, 3, 6);
            if (!s.drive && !(s.hurtT > 0 && ((s.t * 14) | 0) % 2 && s.kind !== 'dead')) An.draw(R, act, { lod: 0 });
            R.end(g);
            /* editor selection: a yellow bracket around the wall / person picked in the live picture */
            if (s.editorSel >= 0) {
                const bracket = (x0, y0, x1, y1) => {
                    const w = Math.max(8, x1 - x0), h = Math.max(8, y1 - y0), c = Math.min(12, w * .3, h * .3);
                    g.save(); g.strokeStyle = '#ffd23c'; g.lineWidth = 2; g.setLineDash([5, 4]); g.strokeRect(x0, y0, w, h); g.setLineDash([]);
                    g.lineWidth = 3; g.beginPath();
                    g.moveTo(x0, y0 + c); g.lineTo(x0, y0); g.lineTo(x0 + c, y0);
                    g.moveTo(x1 - c, y0); g.lineTo(x1, y0); g.lineTo(x1, y0 + c);
                    g.moveTo(x0, y1 - c); g.lineTo(x0, y1); g.lineTo(x0 + c, y1);
                    g.moveTo(x1 - c, y1); g.lineTo(x1, y1); g.lineTo(x1, y1 - c);
                    g.stroke(); g.restore();
                };
                const b = Wd.S.find(q => q.src === s.editorSel && q.building);
                if (b) {
                    const pts = [[b.x0, b.y0, b.z0], [b.x1, b.y0, b.z0], [b.x0, b.y0, b.z1], [b.x1, b.y0, b.z1], [b.x0, b.y1, b.z0], [b.x1, b.y1, b.z0], [b.x0, b.y1, b.z1], [b.x1, b.y1, b.z1]].map(p => R.project(p[0], p[1], p[2])).filter(Boolean);
                    if (pts.length >= 2) { const xs = pts.map(p => p[0]), ys = pts.map(p => p[1]); bracket(Math.min(...xs) - 3, Math.min(...ys) - 3, Math.max(...xs) + 3, Math.max(...ys) + 3); }
                }
                const n = s.npcs.find(q => q.src === s.editorSel) || s.cars.find(q => q.src === s.editorSel);
                if (n) {
                    const a = R.project(n.x, n.y || 0, n.z), h = R.project(n.x, (n.y || 0) + (n.act ? 1.75 : .9), n.z);
                    if (a || h) { const p0 = a || h, p1 = h || a, w = Math.max(12, Math.abs(p0[1] - p1[1]) * .45); bracket(Math.min(p0[0], p1[0]) - w, Math.min(p0[1], p1[1]) - 4, Math.max(p0[0], p1[0]) + w, Math.max(p0[1], p1[1]) + 4); }
                }
            }
            /* first-person cockpit: a dashboard, a wheel and the speed, so the view reads as sitting in the car */
            if (s.drive && s.driveCam !== 'chase') {
                g.fillStyle = 'rgba(12,12,18,.92)'; g.fillRect(0, H - 30, W, 30);
                g.fillStyle = s.drive.col || '#ff8a42'; g.fillRect(W * .08, H - 9, W * .84, 4);
                g.strokeStyle = 'rgba(255,255,255,.5)'; g.lineWidth = 3; g.beginPath(); g.arc(W / 2, H + 4, 28, Math.PI * 1.06, Math.PI * 1.94); g.stroke(); g.lineWidth = 1;
                g.fillStyle = '#ffe14a'; g.font = 'bold 9px monospace'; g.textAlign = 'center'; g.fillText(Math.round(Math.abs(s.drive.v) * 8) + ' KM/H', W / 2, H - 34);
                g.fillStyle = '#9fdcff'; g.font = 'bold 8px monospace'; g.textAlign = 'left'; g.fillText(s.driveCam === 'bumper' ? 'BUMPER CAM' : 'HOOD CAM', 8, H - 34);
                if (s.drive.drift > 0) { g.fillStyle = 'rgba(0,0,0,.5)'; g.fillRect(W / 2 - 30, H - 20, 60, 4); g.fillStyle = s.drive.drift > 1.1 ? '#ff7a2a' : '#ffd23a'; g.fillRect(W / 2 - 30, H - 20, Math.min(1, s.drive.drift / 1.5) * 60, 4); }
            }
            // HUD
            g.font = 'bold 11px monospace'; g.textAlign = 'left'; g.fillStyle = '#ffe14a'; g.fillText('x' + s.coins, 20, 14); g.fillStyle = '#ffe14a'; g.beginPath(); g.arc(12, 10, 5, 0, 6.3); g.fill();
            g.fillStyle = '#fff'; g.fillText('★ ' + s.stars + '/' + s.goal, 8, 28); g.fillStyle = '#ff7a7a'; g.fillText('RED ' + s.reds + '/8', 8, 40);
            for (let i = 0; i < C.health; i++) { g.fillStyle = i < s.health ? (s.health <= 2 ? '#ff4a4a' : '#4ae87a') : 'rgba(0,0,0,.45)'; g.fillRect(W - 12 - (C.health - i) * 9, 6, 7, 10); }
            g.textAlign = 'right'; g.fillStyle = '#fff'; g.font = '9px monospace'; g.fillText('LIVES ' + s.lives, W - 6, 28);
            g.textAlign = 'left'; g.font = 'bold 9px monospace';
            if (s.weapon) { g.fillStyle = '#fff'; g.fillText(s.weapon.info.name.toUpperCase() + ' ' + s.weapon.ammo, 8, H - 8); }
            if (s.power) { const pc = '#' + s.power.info.colour.map(v => Math.max(0, Math.min(255, v | 0)).toString(16).padStart(2, '0')).join(''); g.fillStyle = pc; g.fillText(s.power.info.name.toUpperCase() + ' ' + s.power.t.toFixed(1) + 's', 8, H - 20); }
            if (s.drive) { g.textAlign = 'center'; g.fillStyle = '#fff'; g.fillText(Math.round(Math.abs(s.drive.v) * 8) + ' KM/H', W / 2, H - 20); g.textAlign = 'right'; g.fillStyle = '#9fdcff'; g.font = 'bold 8px monospace'; g.fillText(s.driveCam === 'chase' ? 'V: 1st person' : 'V: 3rd person', W - 6, H - 34); }
            g.textAlign = 'left';
            if (s.msgT > 0 && s.msg) { g.textAlign = 'center'; g.fillStyle = 'rgba(0,0,0,.55)'; g.fillRect(W / 2 - 130, H - 40, 260, 20); g.fillStyle = '#ffe14a'; g.font = 'bold 11px monospace'; g.fillText(s.msg, W / 2, H - 26); }
            if (s.status !== 'play') { g.fillStyle = 'rgba(0,0,0,.6)'; g.fillRect(0, H / 2 - 30, W, 60); g.textAlign = 'center'; g.fillStyle = s.status === 'win' ? '#4ae87a' : '#ff5a5a'; g.font = '18px monospace'; g.fillText(s.status === 'win' ? 'ALL STARS COLLECTED' : 'GAME OVER', W / 2, H / 2 + 6); }
        };
        /* where a world point lands in the 320x240 picture, for the editor's click-to-edit layer */
        s.project = (x, y, z) => R.project(x, y, z);
        s.pick = (sx, sy) => {
            const out = [], pad = 3;
            const add = (src, t, label, x0, y0, x1, y1, depth) => {
                if (src == null || sx < Math.min(x0, x1) - pad || sx > Math.max(x0, x1) + pad || sy < Math.min(y0, y1) - pad || sy > Math.max(y0, y1) + pad) return;
                out.push({ src: src, t: t, label: label, depth: depth || 0 });
            };
            const ptsOf = list => list.map(p => R.project(p[0], p[1], p[2])).filter(Boolean);
            for (const b of Wd.S) {
                if (b.src == null) continue;
                const pts = ptsOf([[b.x0, b.y0, b.z0], [b.x1, b.y0, b.z0], [b.x0, b.y0, b.z1], [b.x1, b.y0, b.z1], [b.x0, b.y1, b.z0], [b.x1, b.y1, b.z0], [b.x0, b.y1, b.z1], [b.x1, b.y1, b.z1]]);
                if (pts.length < 2) continue;
                const xs = pts.map(p => p[0]), ys = pts.map(p => p[1]);
                const c = R.project((b.x0 + b.x1) / 2, (b.y0 + b.y1) / 2, (b.z0 + b.z1) / 2);
                add(b.src, b.building ? 'building' : (b.ramp ? 'ramp' : 'prop'), b.building ? 'Wall / building' : (b.ramp ? 'Ramp' : 'Prop'), Math.min(...xs), Math.min(...ys), Math.max(...xs), Math.max(...ys), c ? c[2] : Math.min(...pts.map(p => p[2])));
            }
            for (const n of s.npcs) {
                const a = R.project(n.x, n.y, n.z), h = R.project(n.x, n.y + 1.75, n.z);
                if (!a && !h) continue; const p0 = a || h, p1 = h || a, w = Math.max(9, Math.abs(p0[1] - p1[1]) * .55);
                add(n.src, 'npc', 'Person', p0[0] - w, Math.min(p0[1], p1[1]) - 4, p0[0] + w, Math.max(p0[1], p1[1]) + 4, Math.min(p0[2], p1[2]));
            }
            for (const q of s.cars) { const p = R.project(q.x, (q.y || 0) + .75, q.z); if (p) add(q.src, 'car', 'Car', p[0] - 18, p[1] - 14, p[0] + 18, p[1] + 14, p[2]); }
            for (const q of s.modelList) { const md = q.model, hh = Math.max(.6, Math.min(4, (md && md.height) || 1)) * (q.scale || 1); const p = R.project(q.x, hh * .5, q.z); if (p) add(q.src, 'model', (md && md.name) || 'Built model', p[0] - 15, p[1] - hh * 6, p[0] + 15, p[1] + hh * 6, p[2]); }
            for (const q of s.toolList) if (!q.got) { const p = R.project(q.x, q.y + .5, q.z); if (p) add(q.src, 'tool', 'Tool', p[0] - 11, p[1] - 11, p[0] + 11, p[1] + 11, p[2]); }
            for (const q of s.powerList) if (!q.got) { const p = R.project(q.x, q.y + .9, q.z); if (p) add(q.src, 'powerup', 'Power-up', p[0] - 11, p[1] - 11, p[0] + 11, p[1] + 11, p[2]); }
            for (const q of s.starList) if (q.show && !q.got) { const p = R.project(q.x, q.y, q.z); if (p) add(q.src, 'star', 'Star', p[0] - 12, p[1] - 12, p[0] + 12, p[1] + 12, p[2]); }
            for (const q of s.coinList) if (!q.got) { const p = R.project(q.x, q.y, q.z); if (p) add(q.src, 'health', 'Pickup', p[0] - 9, p[1] - 9, p[0] + 9, p[1] + 9, p[2]); }
            for (const q of s.en) if (!q.dead || q.sq > 0) { const p = R.project(q.x, q.y + .6, q.z); if (p) add(q.src, 'enemy', 'Enemy', p[0] - 13, p[1] - 20, p[0] + 13, p[1] + 5, p[2]); }
            out.sort((a, b) => a.depth - b.depth);
            return out[0] || null;
        };
        const stepFn = s.step; s.step = k => { stepFn(k); if (C.plane === 'side' && LY) { p.z = 0; p.vz = 0; s.cam.yaw = 0; if (p.x < LY.minX) { p.x = LY.minX; p.vx = Math.max(0, p.vx); } } };
        return { s, C, step: s.step, draw: s.draw };
    };
    A.NRSandbox = SB;
    if (isNode) module.exports = SB; else root.NRSandbox = SB;
})(typeof window !== 'undefined' ? window : globalThis);
