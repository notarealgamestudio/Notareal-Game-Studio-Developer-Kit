/* The 3D skate rework: third-person pushing and steering, chained flips, advanced Z variants,
 * grabs, rail grinds, manuals, V specials, custom trick data and 3D drawing. */
const fs = require('fs'), path = require('path');
const A = require('../kit/nrarcade.js'), Sk = A.NRSkate, NRK = require('../kit/nrkit.js');
let pass = 0, fail = 0;
const t = (n, fn) => { try { fn(); pass++; console.log('  ok   ' + n); } catch (e) { fail++; console.log('  FAIL ' + n + ': ' + e.message); } };
const ok = (v, m) => { if (!v) throw new Error(m || 'assertion failed'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m ? m + ': ' : '') + 'expected ' + JSON.stringify(b) + ', got ' + JSON.stringify(a)); };
const stub = () => {
    const c = { fillStyle: '', font: '', textAlign: '', strokeStyle: '', lineWidth: 1, globalAlpha: 1, lineCap: 'round' };
    ['fillRect', 'strokeRect', 'beginPath', 'moveTo', 'lineTo', 'closePath', 'fill', 'stroke', 'arc', 'save', 'restore', 'translate', 'rotate', 'scale', 'fillText'].forEach(n => c[n] = () => {});
    c.createLinearGradient = () => ({ addColorStop() { } });
    return c;
};
const game = (cfg) => A.create('skate', Object.assign({ spot: 0, seconds: 600 }, cfg || {}), { seed: 2 });

t('the trick book stayed complete', () => {
    ok(Sk.TRICKS.flip.length >= 16, 'flips ' + Sk.TRICKS.flip.length);
    ok(Sk.TRICKS.grab.length >= 14, 'grabs ' + Sk.TRICKS.grab.length);
    ok(Sk.TRICKS.grind.length >= 14, 'grinds ' + Sk.TRICKS.grind.length);
    ok(Sk.TRICKS.manual.length >= 2, 'manuals');   // the book has Manual and Nose Manual, and skate3d reads those two
    ok(Sk.TRICKS.spin.at(-1).deg >= 1080, 'spins');
    ok(Sk.TRICKS.specialMoves.length >= 4, 'V specials');
    ok(Sk.TRICKS.flip.some(x => x.name === 'Laser Flip') && Sk.TRICKS.grab.some(x => x.name === 'Seatbelt Air') && Sk.TRICKS.grind.some(x => x.name === 'Hurricane'), 'named moves');
});

t('the course is a real 3D run with rails and gaps', () => {
    const g = game(), P = g.P;
    ok(P.len > 150, 'course length ' + P.len);
    ok(P.rails.length > 3 && P.rails.every(r => typeof r.x === 'number' && typeof r.z0 === 'number' && r.z1 > r.z0), 'rails are 3D lines');
    ok(P.gaps.length && P.gaps.every(q => q.z1 > q.z0 && q.x1 > q.x0), 'gaps are 3D holes');
    ok(Sk.groundAt(P, 0, -20) === 0 || Sk.groundAt(P, 0, -20) === -999, 'ground query');
});

t('pushing and steering move the skater through the park', () => {
    const g = game(), s = g.s;
    let z0 = s.z;
    for (let i = 0; i < 110; i++) g.step({ ArrowUp: true });
    ok(s.speed > 1, 'rolling speed ' + s.speed.toFixed(2));
    ok(s.z > z0 + 2, 'moved forward ' + (s.z - z0).toFixed(1));
    const yaw0 = s.yaw;
    for (let i = 0; i < 30; i++) g.step({ ArrowUp: true, ArrowRight: true });
    ok(Math.abs(s.yaw - yaw0) > .1, 'steered yaw ' + s.yaw.toFixed(2));
    const fast = s.speed;
    for (let i = 0; i < 30; i++) g.step({ ArrowDown: true });
    ok(s.speed < fast, 'braked ' + s.speed.toFixed(2));
});

t('X can chain a second flip before landing', () => {
    const g = game(), s = g.s;
    s.state = 'air'; s.ground = false; s.y = 4; s.vy = .1; s.air = 8; s.speed = 2; s.z = 30;
    g.step({ x: true });
    const first = s.trick && s.trick.name;
    for (let i = 0; i < 20; i++) g.step({});
    g.step({ x: true });
    ok(first, 'first flip');
    ok(s.combo.length >= 2, 'combo ' + s.combo.join(' + '));
    ok(s.trickChain >= 2, 'flip chain ' + s.trickChain);
});

t('Z + X is an advanced flip and V fires a full-meter special', () => {
    const g = game(), s = g.s;
    s.state = 'air'; s.ground = false; s.y = 4; s.vy = .1; s.air = 8;
    g.step({ z: true, x: true });
    ok(s.trick && /Inward|Laser|Dolphin|Hardflip|Double|Nightmare|Impossible/.test(s.trick.name), 'advanced ' + (s.trick && s.trick.name));
    const h = game(), h2 = h.s;
    h2.state = 'air'; h2.ground = false; h2.y = 4; h2.vy = .1; h2.air = 8; h2.specialOn = true;
    h.step({ v: true });
    ok(h2.specialMove && h2.combo.some(x => x === h2.specialMove.name), 'special ' + (h2.specialMove && h2.specialMove.name));
    ok(!h2.specialOn && h2.special === 0, 'meter spent');
});

t('a grab and a rail grind are both reachable in the air', () => {
    const g = game(), s = g.s;
    s.state = 'air'; s.ground = false; s.y = 3; s.vy = .1; s.air = 8; s.x = 0; s.z = 30;
    g.step({ c: true });
    ok(s.grab && s.combo.includes(s.grab.name), 'grab ' + (s.grab && s.grab.name));
    const h = game(), h2 = h.s, r = h.P.rails[0];
    h2.state = 'air'; h2.ground = false; h2.x = r.x; h2.z = (r.z0 + r.z1) / 2; h2.y = r.y; h2.vy = 0; h2.speed = 2; h2.air = 8;
    h.step({ c: true });
    eq(h2.state, 'grind'); ok(h2.gk && h2.gk.name, 'grind name');
});

t('manuals still balance and score while rolling', () => {
    const g = game(), s = g.s;
    s.z = 20; s.speed = 2;
    g.step({ x: true });
    eq(s.state, 'manual'); ok(s.combo.includes('Manual'), 'manual move');
    const before = s.comboPts;
    for (let i = 0; i < 4; i++) g.step({ ArrowLeft: true });
    ok(s.comboPts > before, 'manual points');
});

t('the 3D course, rig and HUD render every state headlessly', () => {
    const g = game(), s = g.s, c = stub();
    for (const state of ['roll', 'air', 'grind', 'manual', 'bail']) {
        s.state = state; s.ground = state !== 'air' && state !== 'bail'; s.y = 2; s.vy = state === 'air' ? -2 : 0;
        if (state === 'grind') s.grind = g.P.rails[0];
        s.charge = state === 'roll' ? 5 : 0; s.trick = state === 'air' ? Sk.TRICKS.flip[0] : null; s.trickT = 8;
        g.draw(c);
        ok(g.s.proj && g.s.proj.R.drawn > 0, 'drew ' + state);
    }
    for (const look of Object.keys(Sk.LOOKS)) { g.C.look = look; g.draw(c); }
    ok(Sk.colors({ skin: 2, hairc: 1, hair: 0, top: 1, pants: 2, boots: 4, color: '#f5c542', color2: '#4ae8ff' }).deck === '#f5c542', 'colours');
});

t('custom trick data in the project reaches the engine', () => {
    const custom = {
        flip: [{ id: 'testflip', name: 'Test Flip', pts: 999, f: 20, axis: 'long', turns: 1 }],
        grab: [{ id: 'testgrab', name: 'Test Grab', pts: 700, f: 14 }],
        grind: [{ id: 'testgrind', name: 'Test Grind', pts: 650 }],
        manual: [{ id: 'testmanual', name: 'Test Manual', pts: 80 }],
        spin: [{ deg: 180, name: '180', pts: 70 }],
        specialMoves: [{ id: 'testspecial', name: 'Test Special', pts: 1200, f: 30, axis: 'both', turns: 1 }]
    };
    const g = game({ tricks: custom });
    eq(g.T.flip.length, 1); eq(g.T.flip[0].name, 'Test Flip'); eq(g.T.grab[0].pts, 700); eq(g.T.specialMoves[0].name, 'Test Special');
});

t('the Arcade tab exposes the trick book, movement and 3D look controls', () => {
    const src = fs.readFileSync(path.join(__dirname, '..', 'editor', 'editor_templates.js'), 'utf8');
    ok(/Trick book/.test(src), 'trick book panel');
    ok(/pushRate/.test(src) && /airControl/.test(src) && /landWindow/.test(src) && /trickSpeed/.test(src), 'movement fields');
    ok(/SK\.LOOKS/.test(src) && /sky0/.test(src), 'park look fields');
    ok(/NRSkate/.test(src), 'engine wiring');
    ok(/3D X-Games/.test(src) && /Up pushes/.test(src), 'the panel describes the 3D engine and controls');
    ok(/Glorified Crew/.test(src) && /Story cards/.test(src) && /Combo coach/.test(src), 'campaign, story and coach controls');
    ok(/DS: pack all 4 levels/.test(src), 'DS campaign packing control');
});

t('the Glorified Crew campaign has four real 3D levels', () => {
    const names = [];
    for (let i = 0; i < 4; i++) {
        const g = A.create('skate', { campaign: 'glorified', level: i, storyOn: false, coachOn: true, seconds: 600 }, { seed: 2 });
        names.push(g.spot.name);
        /* the run is exactly as long as the pieces built for it; every ghost pick-up has to be on it */
        ok(g.P.len > 60 && g.P.gab.length >= 5, g.spot.name + ' course and gabagool');
        ok(g.P.letters.every(l => l.z > 10 && l.z < g.P.len) && g.P.gab.every(q => q.z > 0 && q.z < g.P.len), g.spot.name + ' letters and gabagool are on the course');
        ok(g.s.goals.some(q => q.k === 'gab'), g.spot.name + ' gabagool goal');
        ok(g.P.npcs.length >= 1, g.spot.name + ' NPCs');
        ok(g.coach.length === 7 && g.coach[0].name === 'Ollie', 'coach cards');
        g.draw(stub());
    }
    eq(names.join('|'), 'NORTH CALDWELL|SATRIALE\'S|BADA BING|WASTE MANAGEMENT');
    const bing = A.create('skate', { campaign: 'glorified', level: 2, storyOn: false }, { seed: 2 });
    ok(bing.P.hoors.length === 3 && bing.P.shooter && bing.P.shooter.after === 2, 'Bada Bing hoors and crack ho');
});

t('campaign story cards stop play until they are read', () => {
    const g = A.create('skate', { campaign: 'glorified', level: 0, storyOn: true, seconds: 600 }, { seed: 2 }), s = g.s;
    ok(s.card && s.card.lines.length === 4 && /Christopher/.test(s.card.lines[0].who), 'intro card');
    const z0 = s.z;
    for (let i = 0; i < 4; i++) { g.step({ z: true }); g.step({}); }
    ok(!s.card, 'card closed');
    g.step({ ArrowUp: true });
    ok(s.z >= z0, 'play resumed');
});

t('campaign pickups, hoors and the crack ho all fire in play', () => {
    const home = A.create('skate', { campaign: 'glorified', level: 0, storyOn: false, seconds: 600 }, { seed: 2 });
    home.s.x = home.P.gab[0].x; home.s.z = home.P.gab[0].z; home.step({});
    ok(home.s.gab === 1 && home.P.gab[0].got, 'gabagool collected');
    const bing = A.create('skate', { campaign: 'glorified', level: 2, storyOn: false, seconds: 600 }, { seed: 2 }), s = bing.s, h = bing.P.hoors[0];
    s.state = 'air'; s.ground = false; s.y = 1.4; s.vy = .05; s.air = 8; s.x = h.x; s.z = h.z; s.trick = { name: 'Kickflip', f: 20 }; s.trickT = 1; bing.step({});
    ok(s.hoors === 1 && h.got && s.combo.some(n => /KICKFLIP OVER/.test(n)), 'kickflip over a hoor');
    s.hoors = 2; s.x = bing.P.shooter.x; s.z = bing.P.shooter.z; s.state = 'roll'; s.ground = true; s.y = 0;
    for (let i = 0; i < 160; i++) bing.step({});
    ok(s.shooterOn && s.state === 'bail', 'crack ho shoots after two hoors');
});

t('the DS SKCH section carries the seven coach cards', () => {
    const block = NRK.buildDSSkate({ arcade: { mode: 'skate', cfg: { coachOn: true, coach: [{ name: 'TEST OLLIE', combo: 'HOLD TEST', hint: 'POP TEST' }] } } }).block;
    const dv = new DataView(block.buffer), n = dv.getUint32(16, true);
    let off = -1, size = 0; for (let i = 0; i < n; i++) if (String.fromCharCode(...block.subarray(20 + i * 12, 24 + i * 12)) === 'SKCH') { off = dv.getUint32(24 + i * 12, true); size = dv.getUint32(28 + i * 12, true); }
    ok(off > 0 && size === 340, 'SKCH section ' + size);
    ok(block[off] === 7 && String.fromCharCode(...block.subarray(off + 4, off + 14)) === 'TEST OLLIE', 'first card packed');
});

t('the DS SKLV section carries four campaign levels', () => {
    const block = NRK.buildDSSkate({ arcade: { mode: 'skate', cfg: { campaign: 'glorified' } } }).block;
    const dv = new DataView(block.buffer), n = dv.getUint32(16, true);
    let off = -1, size = 0; for (let i = 0; i < n; i++) if (String.fromCharCode(...block.subarray(20 + i * 12, 24 + i * 12)) === 'SKLV') { off = dv.getUint32(24 + i * 12, true); size = dv.getUint32(28 + i * 12, true); }
    ok(off > 0, 'SKLV section exists');
    eq(size, 4 + 4 * 336, 'four 336-byte level records');
    eq(block[off], 4, 'four levels');
    const titles = []; for (let i = 0; i < 4; i++) { const o = off + 4 + i * 336; let s = ''; for (let k = 0; k < 24 && block[o + k]; k++) s += String.fromCharCode(block[o + k]); titles.push(s); }
    eq(titles.join('|'), "NORTH CALDWELL|SATRIALE'S|BADA BING|WASTE MANAGEMENT", 'level titles');
    eq(block.slice(off + 4 + 28, off + 4 + 29)[0], 1, 'first park blob is present');
});

t('a vert ramp launches the skater into real air off the lip, and tricks score in it', () => {
    const g = game({ spot: 1 }), P = g.P, s = g.s;
    const qp = P.ramps.find(r => r.kind === 'qp' && r.x1 > 0);
    ok(qp, 'a quarter pipe on the course');
    s.x = (qp.x0 + qp.x1) / 2; s.z = qp.z0 - 2; s.yaw = 0; s.speed = 4.2; s.ground = true; s.state = 'roll'; s.y = 0;
    let air = 0, maxY = 0, launch = null, flipAt = 0;
    for (let f = 0; f < 360; f++) {
        const k = { ArrowUp: true };
        if (launch && !flipAt && f === launch + 6) { k.x = true; flipAt = f; }
        g.step(k);
        if (s.state === 'air') { air++; maxY = Math.max(maxY, s.y); if (launch == null && s.z > qp.z1 - .2) launch = f; }
    }
    ok(launch != null && air > 40, 'left the lip into the air (air ' + air + ' frames)');
    ok(maxY > qp.h1 + .6, 'got above the lip (peak ' + maxY.toFixed(2) + ' m over a ' + qp.h1 + ' m lip)');
    ok(s.tricks > 0 && /Kickflip|Heelflip|Shove|Varial|Tre|Hardflip|Impossible|Laser|Dolphin|Nightmare/i.test((s.lastMove || '') + ' ' + s.combo.join(' ')), 'a flip scored in the vert air (' + s.lastMove + ')');
});

t('every gap on every park can be cleared at speed, so the course past it is reachable', () => {
    const spots = [0, 1, 2];
    spots.forEach(spot => {
        const probe = game({ spot: spot, seconds: 600 });
        probe.P.gaps.forEach((gap, gi) => {
            ok(gap.z1 - gap.z0 <= 2.4, 'spot ' + spot + ' gap ' + gi + ' is ollie-sized (' + (gap.z1 - gap.z0).toFixed(1) + ' m)');
            const g = game({ spot: spot, seconds: 600 }), s = g.s;
            s.x = 0; s.z = gap.z0 - 4; s.y = 0; s.yaw = 0; s.speed = 4.2; s.ground = true; s.state = 'roll';
            let cleared = false, popped = false;
            for (let f = 0; f < 300 && !cleared; f++) {
                const k = { ArrowUp: true };
                if (!popped && s.z > gap.z0 - .7) k.z = true;
                if (k.z && s.z > gap.z0 - .1) popped = true;
                g.step(k);
                ok(s.state !== 'bail', 'spot ' + spot + ' gap ' + gi + ': bailed at z ' + s.z.toFixed(1));
                if (s.z > gap.z1 + 1.2) cleared = true;
            }
            ok(cleared, 'spot ' + spot + ' gap ' + gi + ' cleared');
        });
    });
});

t('the whole park width is rideable and the transitions sit inside it', () => {
    const g = game({ courseWidth: 18 }), P = g.P, s = g.s;
    eq(P.width, 18, 'the park is as wide as the project asked');
    ok(P.ramps.every(r => r.x0 >= -P.width / 2 && r.x1 <= P.width / 2), 'every ramp is inside the park');
    s.x = 0; s.z = 4; s.yaw = Math.PI / 2; s.speed = 4.2; s.ground = true; s.state = 'roll';
    for (let f = 0; f < 260; f++) g.step({ ArrowUp: true });
    ok(Math.abs(s.x) > P.width / 2 - .6 && Math.abs(s.x) < P.width / 2, 'rode to the outer edge (x ' + s.x.toFixed(2) + ' of ' + P.width + ')');
});

t('a player can ride every park from the start line to the finish', () => {
    /* the far end of a park used to be scenery: the run was 220 m whatever was built, so the last pieces, the letters and
       the finish sat past the end of the ground. This skates each park from the start the way a player does - hold Up,
       ollie the gaps - and insists it reaches the finish line without falling through the course. */
    const parks = [0, 1, 2].map(s => ({ spot: s })).concat([0, 1, 2, 3].map(l => ({ campaign: 'glorified', level: l })));
    for (const cfg of parks) {
        /* story cards hold play until they are read (their own test covers that), so start past the card */
        const g = game(Object.assign({ storyOn: false }, cfg, { seconds: 600 })), P = g.P, s = g.s;
        let bails = 0;
        for (let f = 0; f < 9000 && s.status === 'play'; f++) {
            const k = { ArrowUp: true };
            const gap = P.gaps.find(q => s.x > q.x0 && s.x < q.x1 && q.z0 - s.z > .4 && q.z0 - s.z < 1.1);
            if (gap && s.ground) k.z = true;
            g.step(k);
            if (s.state === 'bail') bails++;
        }
        const name = cfg.campaign ? 'level ' + cfg.level : 'spot ' + cfg.spot;
        ok(s.status !== 'play', name + ' reached the finish line (status ' + s.status + ' at z ' + s.z.toFixed(1) + ' of ' + P.len.toFixed(1) + ')');
        ok(s.z > P.len, name + ' skated past the last piece (' + s.z.toFixed(1) + ' of ' + P.len.toFixed(1) + ' m)');
        eq(bails, 0, name + ' never fell through the course');
    }
});

t('every Tony Soprano level has a vert ramp you can ride straight into', () => {
    for (let level = 0; level < 4; level++) {
        const g = A.create('skate', { campaign: 'glorified', level, storyOn: false, seconds: 600 }, { seed: 2 }), P = g.P, s = g.s;
        const qp = P.ramps.find(r => r.kind === 'qp' || r.kind === 'bowl');
        ok(qp, 'level ' + level + ' has a transition');
        ok(qp.x0 <= -P.width / 2 + .5 && qp.x1 >= P.width / 2 - .5, 'level ' + level + ' vert ramp spans the lane, so holding Up reaches it');
        ok(qp.h1 > 1.5, 'level ' + level + ' lip is ' + qp.h1 + ' m');
        ok(P.ramps.some(r => r.z0 >= qp.z0 && r.h0 === qp.h1 && r.h1 === 0), 'level ' + level + ' has the landing transition behind the lip');
    }
});

t('a vert air takes a full THPS line: two flips, a grab and a spin, then lands back on the transition', () => {
    const g = A.create('skate', { campaign: 'glorified', level: 0, storyOn: false, seconds: 600 }, { seed: 2 }), P = g.P, s = g.s;
    const qp = P.ramps.find(r => r.kind === 'qp' || r.kind === 'bowl');
    s.x = 0; s.z = qp.z0 - 3; s.y = 0; s.yaw = 0; s.speed = 4.2; s.ground = true; s.state = 'roll';
    let air = 0, peak = 0, vert = 0, land = null;
    for (let f = 0; f < 300; f++) {
        const k = { ArrowUp: true };
        if (s.state === 'air') {
            if (s.air === 4 || s.air === 16) k.x = true;                 /* X twice: the second flip chains */
            if (s.air > 6 && s.air < 40) k.c = true;                     /* C held: the grab scores while it is held */
            if (s.air > 24 && s.air < 46) k.ArrowRight = true;           /* arrows: the spin */
        }
        g.step(k);
        if (s.state === 'air') { air++; peak = Math.max(peak, s.y); vert = Math.max(vert, s.vert); }
        else if (air && !land) land = { y: s.y, onRamp: !!s.onRamp, state: s.state };
    }
    ok(air >= 60, 'hang time for a line (' + air + ' frames)');
    ok(peak > qp.h1 + 1.1, 'got above the lip (peak ' + peak.toFixed(2) + ' m over a ' + qp.h1 + ' m lip)');
    eq(vert, 1, 'the air is a vert air');
    ok(s.tricks >= 4, 'four moves in one air (' + s.tricks + ': ' + s.combo.join(' + ') + ')');
    ok(s.combo.filter(n => /Kickflip|Heelflip|Shove|Varial|Tre|Hardflip|Impossible|Laser|Dolphin|Nightmare/i.test(n)).length >= 2, 'two flips chained');
    ok(s.combo.some(n => /Indy|Melon|Nose|Tail|Stalefish|Mute|Method|Japan|Truck|Seatbelt|Christ|Grab/i.test(n)), 'a grab');
    ok(/180|360|540|720/.test(s.lastMove || ''), 'the spin scored at the landing (' + s.lastMove + ')');
    ok(s.comboPts >= 400, 'the line is worth points (' + s.comboPts + ')');
    ok(land && land.state === 'roll', 'landed it (' + (land && land.state) + ')');
    ok(land && land.onRamp, 'landed back on the transition, not the flat');
});

t('R reverts right after a vert landing and keeps the combo alive', () => {
    const g = A.create('skate', { campaign: 'glorified', level: 0, storyOn: false, seconds: 600 }, { seed: 2 }), s = g.s;
    const qp = g.P.ramps.find(r => r.kind === 'qp' || r.kind === 'bowl');
    s.x = 0; s.z = qp.z0 - 3; s.y = 0; s.yaw = 0; s.speed = 4.2; s.ground = true; s.state = 'roll';
    let air = 0, landedAt = -1, revert = null;
    for (let f = 0; f < 320; f++) {
        const k = { ArrowUp: true };
        if (landedAt >= 0 && f === landedAt + 3) k.r = true;
        g.step(k);
        if (s.state === 'air') air++;
        if (air && s.state === 'roll' && landedAt < 0) { landedAt = f; revert = s.revertT; }
    }
    ok(air >= 60, 'a vert air first (' + air + ' frames)');
    ok(revert > 0, 'the landing opened a revert window (' + revert + ')');
    ok(s.combo.includes('REVERT'), 'the revert scored (' + s.combo.join(' + ') + ')');
    ok(s.comboT > 0, 'the combo is still alive after the revert');
});

t('R in the air at the side of the park rides the wall, then drops off it', () => {
    const g = game(), s = g.s;
    s.state = 'air'; s.ground = false; s.y = 1.7; s.vy = .02; s.air = 8; s.speed = 3; s.x = g.P.width / 2 - .6; s.z = 30;
    g.step({ r: true });
    ok(s.wall, 'stuck to the wall');
    ok(s.combo.includes('WALL RIDE'), 'the wall ride scored');
    const x0 = s.x, z0 = s.z;
    for (let i = 0; i < 6; i++) g.step({});
    ok(s.wall && Math.abs(s.x - x0) < .5, 'held the wall in x (' + s.x.toFixed(2) + ' vs ' + x0.toFixed(2) + ')');
    ok(s.z > z0 + .1, 'slid along it (' + (s.z - z0).toFixed(2) + ' m)');
    ok(Math.abs(s.y - 1.7) < .5, 'stayed up on it (' + s.y.toFixed(2) + ' m)');
    for (let i = 0; i < 45; i++) g.step({});
    ok(!s.wall, 'dropped off when the ride ran out');
});

t('R at the vert lip stalls on the coping and Z drops back in', () => {
    const g = A.create('skate', { campaign: 'glorified', level: 0, storyOn: false, seconds: 600 }, { seed: 2 }), s = g.s;
    const qp = g.P.ramps.find(r => r.kind === 'qp' || r.kind === 'bowl');
    s.x = 0; s.z = qp.z0 - 3; s.y = 0; s.yaw = 0; s.speed = 4.2; s.ground = true; s.state = 'roll';
    let lipAt = -1, dropAt = -1;
    for (let f = 0; f < 320 && dropAt < 0; f++) {
        const k = { ArrowUp: true }, rp = s.onRamp;
        if (s.state === 'roll' && rp && rp.h1 > rp.h0 && s.z > rp.z1 - 1.4) k.r = true;
        if (s.state === 'lip' && lipAt < 0) lipAt = f;
        if (lipAt >= 0 && f === lipAt + 25) k.z = true;
        g.step(k);
        if (s.state === 'air' && lipAt >= 0) dropAt = f;
    }
    ok(lipAt >= 0, 'stalled on the lip');
    ok(s.combo.includes('LIP STALL'), 'the lip stall scored (' + s.combo.join(' + ') + ')');
    ok(dropAt > lipAt, 'dropped back in with Z');
    ok(s.combo.includes('DROP IN'), 'the drop-in scored');
    ok(s.vert === 1, 'and it drops into a vert air');
    eq(s.state, 'air');
});

console.log('\n' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
