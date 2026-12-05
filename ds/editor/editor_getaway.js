/* editor_getaway.js - the GETAWAY tab: one open-world game made of six borrowed engines, all editable as data.
 *
 * It writes P.getaway (the object the engine plays and the Getaway Valley template starts from):
 *   the car (kind/nrphys handling table), the getaway job timer and pay, the diner shift, the wrestling bout
 *   (move damage comes from kit/nrwrestling64.js), the skate bank rate (trick values from kit/nrarcade.js) and
 *   Moonlight Holler's crops (kit/nrmoonlight.js). Nothing here is a mock-up: the preview is the engine.
 */
function getawayData() {
    if (typeof NRGetaway === 'undefined') return null;
    /* normalise once, then keep the same object, so every input in the tab edits the live project data */
    if (!P.getaway || !Array.isArray(P.getaway.crops) || !Array.isArray(P.getaway.relics) || !P.getaway.colours) P.getaway = NRGetaway.normalise(P.getaway || {});
    P.arcade = P.arcade || { mode: 'getaway', cfg: P.getaway };
    P.arcade.mode = 'getaway'; P.arcade.cfg = P.getaway;
    if (!P.genre) P.genre = 'getaway';
    return P.getaway;
}
function getawayPreview(cfg, seed) {
    if (typeof NRArcade === 'undefined' || typeof NRGetaway === 'undefined') return null;
    return NRArcade.create('getaway', cfg || getawayData(), { seed: seed == null ? (cfg && cfg.seed) || 7 : seed });
}
function getawayTab(main) {
    if (typeof NRGetaway === 'undefined') { main.append(el('p', {}, 'The Getaway engine is not loaded in this build.')); return; }
    const cfg = getawayData(), box = el('div', { class: 'pane' });
    const num = (label, key, mn, mx, step, obj) => el('label', {}, label + ' ', el('input', {
        type: 'number', min: mn, max: mx, step: step || 1, value: (obj || cfg)[key], style: 'width:78px',
        onchange: e => { (obj || cfg)[key] = Math.max(mn, Math.min(mx, +e.target.value || mn)); dirty = true; getawayData(); }
    }));
    const txt = (label, key, len, obj) => el('label', {}, label + ' ', el('input', {
        value: (obj || cfg)[key] || '', maxlength: len || 30,
        onchange: e => { (obj || cfg)[key] = e.target.value.slice(0, len || 30); dirty = true; getawayData(); }
    }));
    const colour = (label, key) => el('label', {}, label + ' ', el('input', {
        type: 'color', value: cfg.colours[key], style: 'width:38px;height:26px;padding:0;background:none;border:none',
        oninput: e => { cfg.colours[key] = e.target.value; dirty = true; getawayData(); }
    }));

    box.append(el('h2', {}, '🌆 Getaway Valley'),
        el('p', { class: 'hint' }, 'One open-world town assembled from the engines already in the studio: the car handling of Cruise / Richmond (kit/nrphys.js), the Wrestling 64 move table, the skate engine\'s trick values, the Convenience Store shift loop, ICW\'s walkable town and Moonlight Holler\'s crops, plus a street race, fishing, a crate puzzle, a shrine, twelve relics and named faces from the other games, and — for the violent half — three guns, crew shootouts with waves that shoot back, drive-bys, and an armed police pursuit whose cruiser shoots at your car and PITs you at speed. Everything below is the game; press Play and the same engine runs.'),
        el('div', { class: 'row wrap' }, txt('Title', 'title', 30), num('Cash goal', 'goalCash', 50, 99999), num('Start cash', 'cash', 0, 9999), num('Seed', 'seed', 1, 99999), num('Day', 'day', 1, 99),
            el('label', {}, 'Police ', el('input', { type: 'checkbox', checked: cfg.police, onchange: e => { cfg.police = e.target.checked; dirty = true; getawayData(); } }))));

    /* the car — the real handling table, so choosing a car changes how it drives */
    const cars = (typeof NRPhys !== 'undefined' ? NRPhys.vehicles() : [cfg.car]).filter(n => ['stallion', 'sentinel', 'cheetah', 'infernus', 'banshee', 'police', 'taxi', 'mule', 'blista', 'manana', 'kuruma', 'patriot', 'peren'].includes(n));
    const carSel = el('select', { onchange: e => { cfg.car = e.target.value; if (!cfg.cars.includes(cfg.car)) cfg.cars = [cfg.car].concat(cfg.cars).slice(0, 8); dirty = true; getawayData(); } },
        ...cars.map(c => el('option', { value: c, selected: c === cfg.car }, c)));
    const spec = (() => { try { return NRPhys.vehicle(cfg.car); } catch (e) { return null; } })();
    box.append(el('div', { class: 'builder' }, el('h3', {}, 'The car (handling from the physics library)'),
        el('div', { class: 'row wrap' }, el('label', {}, 'Car ', carSel),
            spec ? el('span', { class: 'hint' }, 'mass ' + spec.mass + 'kg · top ' + Math.round(spec.maxSpeed * 3.6) + 'km/h · 0-100 accel ' + spec.accel + ' · grip ' + spec.grip + ' · slide ' + spec.slide + ' · ' + spec.gears + ' gears') : null)));

    /* the five other loops */
    box.append(el('div', { class: 'builder' }, el('h3', {}, 'Getaway jobs (Cruise / Richmond chase)'),
        el('div', { class: 'row wrap' }, num('Pay $', 'pay', 10, 9999, 1, cfg.getaway), num('Timer (s)', 'seconds', 10, 300, 1, cfg.getaway)),
        el('p', { class: 'hint' }, 'Take a job on the plaza, reach the marker before the timer; finishing it raises heat and sends a police car after you. Lose them by distance, or get busted on foot and lose 20% of your cash.')));
    /* the pursuit: the cruiser's gun and its PIT, every number the chase reads */
    box.append(el('div', { class: 'builder' }, el('h3', {}, 'The police chase (armed pursuit)'),
        el('div', { class: 'row wrap' }, num('Shot damage ', 'gunDmg', 1, 99, 1, cfg.pursuit), num('Shot rate (s) ', 'gunRate', .2, 5, .1, cfg.pursuit), num('Shot range ', 'gunRange', 5, 80, 1, cfg.pursuit), num('Shot spread ', 'spread', .01, .5, .01, cfg.pursuit)),
        el('div', { class: 'row wrap' }, num('PIT above speed ', 'pitSpeed', 0, 40, 1, cfg.pursuit), num('PIT spin (rad) ', 'pitKick', 0, 1.5, .05, cfg.pursuit), num('PIT cooldown (s) ', 'pitRate', 1, 20, .5, cfg.pursuit), num('PIT damage ', 'pitDmg', 0, 99, 1, cfg.pursuit)),
        el('p', { class: 'hint' }, 'Raise heat (a job, a cleared shootout) and the cruiser comes. It opens fire at your car as well as at you on foot, and when it is alongside above the PIT speed it turns your rear quarter and half-spins you out for the PIT damage. Set PIT spin to 0 for guns only. Bullets that hit the car cost half health; being busted on foot still costs 20% of your cash.')));
    /* shifts: the same loop at different workplaces, each with its own numbers */
    box.append(el('div', { class: 'builder' }, el('h3', {}, 'Shifts at different places (Convenience Store loop)'),
        el('p', { class: 'hint' }, 'Clock in with Z at each workplace: a bar sweeps left and right, press Z while it is in the green, and three mistakes get you let go for the day. Each row is one workplace, matched to a building by its place id.'),
        ...cfg.jobs.map((j, i) => el('div', { class: 'row wrap' },
            el('b', { style: 'min-width:74px' }, (i + 1) + '. ' + j.place),
            txt('Name', 'name', 24, j), num('Pay $', 'pay', 1, 999, 1, j), num('Customers', 'customers', 1, 12, 1, j),
            num('Green window', 'window', .05, .45, .01, j), num('Bar speed', 'speed', .4, 5, .1, j)))));

    /* guns and the crew: the numbers behind every shootout */
    box.append(el('div', { class: 'builder' }, el('h3', {}, 'Guns and violent action (the shooter loop)'),
        el('div', { class: 'row wrap' }, num('Your health ', 'hp', 10, 999, 1, cfg.combat), num('Waves ', 'waves', 1, 9, 1, cfg.combat), num('Crew per wave ', 'perWave', 1, 9, 1, cfg.combat), num('Crew health ', 'thugHp', 5, 999, 1, cfg.combat), num('Crew damage ', 'thugDmg', 1, 99, 1, cfg.combat), num('Crew rate (s) ', 'thugRate', .2, 5, .1, cfg.combat), num('Purse $ ', 'pay', 10, 9999, 1, cfg.combat), num('Bounty each $ ', 'bounty', 0, 999, 1, cfg.combat), num('Heat after ', 'heat', 0, 100, 1, cfg.combat)),
        ...cfg.weapons.map((w, i) => el('div', { class: 'row wrap' },
            el('b', { style: 'min-width:74px' }, 'W' + (i + 1)),
            txt('Name', 'name', 12, w), num('Damage ', 'dmg', 1, 999, 1, w), num('Rate (s) ', 'rate', .05, 3, .05, w), num('Magazine ', 'mag', 1, 99, 1, w), num('Spread ', 'spread', .01, .5, .01, w), num('Range ', 'range', 5, 80, 1, w))),
        el('p', { class: 'hint' }, 'At the warehouse Z starts a crew shootout: waves of crew close in and shoot, X fires at the nearest one, R swaps weapon on foot, Z punches anyone in reach. Every kill pays the bounty; clearing every wave pays the purse and raises heat. X is a drive-by in the car, and the police chase below is armed: the cruiser shoots at you on foot or driving, and PITs you.')));
    box.append(el('div', { class: 'builder' }, el('h3', {}, 'Wrestling bout (Wrestling 64 moves)'),
        el('div', { class: 'row wrap' }, txt('Opponent', 'name', 12, cfg.wrestle), num('Opponent HP', 'hp', 5, 999, 1, cfg.wrestle), num('Purse $', 'pay', 1, 999, 1, cfg.wrestle), num('Their pace (s)', 'cool', .3, 4, .1, cfg.wrestle)),
        el('p', { class: 'hint' }, 'The three moves and their damage come from kit/nrwrestling64.js: ' + NRGetaway.MOVES.map(m => m.name + ' ' + m.dmg).join(' · ') + '. Z jab builds spirit, X body slam, C stunner at 100 spirit.')));
    box.append(el('div', { class: 'builder' }, el('h3', {}, 'Skate park (trick values from the skate engine)'),
        el('div', { class: 'row wrap' }, num('Points per $1', 'bank', 1, 999, 1, cfg.skate)),
        el('p', { class: 'hint' }, 'Z ollies, X flips in the air (Kickflip 150, 360 Flip 300, Impossible 260...), grind the rails, then press Z at the park to bank the points.')));
    box.append(el('div', { class: 'builder' }, el('h3', {}, 'The farm (Moonlight Holler crops)'),
        el('div', { class: 'row wrap' }, num('Plots', 'plots', 1, 8, 1, cfg.farm), el('label', {}, 'Default crop ', el('select', { onchange: e => { cfg.farm.crop = e.target.value; dirty = true; getawayData(); } }, ...cfg.crops.map(c => el('option', { value: c.name, selected: c.name === cfg.farm.crop }, c.name))))),
        el('div', { class: 'row wrap' }, ...cfg.crops.flatMap((c, i) => [
            el('label', {}, c.name + ' days ', el('input', { type: 'number', min: 1, max: 40, value: c.days, style: 'width:56px', onchange: e => { c.days = Math.max(1, Math.min(40, +e.target.value || 1)); dirty = true; getawayData(); } })),
            el('label', {}, 'sell $', el('input', { type: 'number', min: 1, max: 999, value: c.sell, style: 'width:64px', onchange: e => { c.sell = Math.max(1, Math.min(999, +e.target.value || 1)); dirty = true; getawayData(); } })),
            el('span', { class: 'hint', style: 'margin-right:10px' }, '×' + c.yield)
        ])),
        el('p', { class: 'hint' }, 'Z on the plot plants, Z again waters, Z when it is grown harvests. Watered crops grow when the day turns (every two minutes).')));

    /* the wider Notareal crossover: levels, race, fishing, puzzle, shrine and the town clock */
    box.append(el('div', { class: 'builder' }, el('h3', {}, 'The rest of the universe'),
        el('div', { class: 'row wrap' }, num('Day length (s)', 'dayLength', 30, 900), num('All relics bonus $', 'relicPay', 0, 9999),
            el('span', { class: 'hint' }, 'Levels come from doing things (jobs, bouts, crops, relics); each level is +3% foot speed.')),
        el('div', { class: 'row wrap' }, num('Race purse $', 'pay', 10, 9999, 1, cfg.race), num('Race timer (s)', 'seconds', 20, 300, 1, cfg.race)),
        el('div', { class: 'row wrap' }, num('Fish price $', 'pay', 1, 999, 1, cfg.fish), num('Casts', 'tries', 1, 9, 1, cfg.fish), num('Bite window', 'window', .05, .4, .01, cfg.fish)),
        el('div', { class: 'row wrap' }, num('Puzzle prize $', 'pay', 1, 999, 1, cfg.puzzle), num('Shrine cost $', 'cost', 1, 999, 1, cfg.shrine), num('Blessing speed', 'speed', 0, .5, .01, cfg.shrine)),
        el('p', { class: 'hint' }, 'Race: at the garage in the car, X starts four checkpoints against a rival on the same handling table. Fishing: at the pond, Z when the float dips. Puzzle: at the museum, push three crates onto the plates. Shrine: X at the plaza sells a permanent speed blessing.')));

    /* the relics and the faces: the names and lines that carry the other games into this town */
    const textTable = (title, list, note) => {
        const wrap = el('div', { class: 'builder' }, el('h3', {}, title), el('p', { class: 'hint' }, note));
        list.forEach((q, i) => {
            wrap.append(el('div', { class: 'row wrap' },
                el('label', {}, '#' + (i + 1) + ' ', el('input', {
                    value: q.name, maxlength: 24, style: 'width:150px',
                    onchange: e => { q.name = e.target.value.slice(0, 24); dirty = true; getawayData(); }
                })),
                el('label', {}, 'line ', el('input', {
                    value: q.line, maxlength: 120, style: 'width:min(100%,420px)',
                    onchange: e => { q.line = e.target.value.slice(0, 120); dirty = true; getawayData(); }
                }))));
        });
        return wrap;
    };
    box.append(textTable('The ' + cfg.relics.length + ' Notareal relics', cfg.relics, 'Each one is a keepsake from another engine, hidden on a road intersection. Picking one up pays XP and tells its line; all of them pay the relic bonus.'));
    box.append(textTable('Faces you meet (' + cfg.cast.length + ')', cfg.cast, 'Each face stands somewhere in town; Z next to them speaks the line. Rename them and rewrite the lines freely.'));
    box.append(el('div', { class: 'builder' }, el('h3', {}, 'Radio stations'),
        el('div', { class: 'row wrap' }, ...cfg.radio.stations.map((sname, i) => el('label', {}, (i + 1) + ' ', el('input', {
            value: sname, maxlength: 24, style: 'width:150px',
            onchange: e => { cfg.radio.stations[i] = e.target.value.slice(0, 24); dirty = true; getawayData(); }
        })))),
        el('p', { class: 'hint' }, 'R in the car cycles these. No speaker on this screen, so the station name is the detail.')));

    /* colours */
    box.append(el('div', { class: 'builder' }, el('h3', {}, 'The town\'s look'),
        el('div', { class: 'row wrap' }, colour('Road', 'road'), colour('Pavement', 'walk'), colour('Buildings', 'build'), colour('Roofs', 'roof'), colour('Grass', 'grass'), colour('Marker', 'mark'))));

    /* preview */
    const preview = el('div', { class: 'builder' }), pc = el('canvas', { width: 320, height: 240, tabindex: '0', style: 'width:min(100%,640px);image-rendering:pixelated;background:#000;border-radius:8px;display:block;outline:none' });
    const keys = {}; let game = getawayPreview(cfg), raf = 0, snapshot = JSON.stringify(cfg), tick = 0;
    const tap = k => { keys[k] = true; setTimeout(() => keys[k] = false, 90); };
    const pad = el('div', { class: 'row wrap' },
        el('button', { class: 'mini', onclick: () => tap('ArrowUp') }, '▲ walk / gas'),
        el('button', { class: 'mini', onclick: () => tap('ArrowDown') }, '▼ back / brake'),
        el('button', { class: 'mini', onclick: () => tap('ArrowLeft') }, '◀ turn'),
        el('button', { class: 'mini', onclick: () => tap('ArrowRight') }, 'turn ▶'),
        el('button', { class: 'mini', onclick: () => tap('z') }, 'Z act'),
        el('button', { class: 'mini', onclick: () => tap('x') }, 'X shoot / special'),
        el('button', { class: 'mini', onclick: () => tap('c') }, 'C sprint / punch'),
        el('button', { class: 'mini', onclick: () => tap('r') }, 'R weapon / radio'),
        el('button', { class: 'mini', onclick: () => tap('v') }, 'V board / car'),
        el('button', { class: 'alt mini', onclick: () => { game = getawayPreview(cfg); } }, '↻ Restart'),
        el('span', { class: 'hint' }, 'Or click the picture and use the keyboard.'));
    pc.onpointerdown = () => pc.focus();
    pc.onkeydown = e => { if (['ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight', ' '].includes(e.key)) e.preventDefault(); keys[e.key] = true; keys[e.key.toLowerCase()] = true; };
    pc.onkeyup = e => { keys[e.key] = false; keys[e.key.toLowerCase()] = false; };
    const loop = t => {
        if (!pc.isConnected) { cancelAnimationFrame(raf); return; }
        const g = pc.getContext('2d'); if (!g) return;
        if (game) {
            if (++tick % 30 === 0) { const now = JSON.stringify(cfg); if (now !== snapshot) { snapshot = now; game = getawayPreview(cfg); } }
            try { game.step(keys); game.draw(g); } catch (err) { g.fillStyle = '#300'; g.fillRect(0, 0, 320, 240); g.fillStyle = '#fff'; g.font = '12px monospace'; g.fillText('engine error: ' + err.message, 8, 20); }
        }
        raf = requestAnimationFrame(loop);
    };
    raf = requestAnimationFrame(loop);
    preview.append(el('h3', {}, 'Play the whole valley here'), pc, pad,
        el('p', { class: 'hint' }, 'Start outside the garage. Z gets in the car; X at the garage races a rival, R changes station. On foot: the plaza for a getaway job (X blesses at the shrine), the diner and the store for a shift, the gym to fight, the park to skate, the farm to plant, the museum for the crate puzzle, the pond to fish, and the warehouse for a crew shootout you can walk into with X, R and Z. Space jumps, and the map in the strip shows the ten places and every relic still out there.'));

    box.append(preview, el('p', { class: 'hint' }, 'Honest limit: this is a studio / desktop-window game. A DS cartridge needs this open-world engine written in C, and this computer has no ARM toolchain, so no ROM is built here. The data is the game either way.'));
    main.append(box);
}
