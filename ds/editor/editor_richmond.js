/* ------------------------------------------------------------------ Richmond 64 tab: the city, the car, the guns, the crews, the runs, the look, the rules and the ROM
 *
 * Everything the N64 engine reads comes from one data block (kit/nrrichmond64.js writes it, the engine parses it),
 * so every control on this tab reaches the exported .z64 without a compiler and without touching code.
 */

/* the project's Richmond 64 game, created from the engine defaults on first open */
function richmondCfg() {
    const C = NRRichmond64;
    if (!P.richmond64 || !Array.isArray(P.richmond64.districts) || !P.richmond64.districts.length) {
        P.richmond64 = JSON.parse(JSON.stringify(C.DEFAULT));
        P.richmond64.rules = C.ruleDefaults();
    }
    const D = P.richmond64;
    if (!D.rules) D.rules = C.ruleDefaults();
    C.RULES.forEach(r => { if (D.rules[r.key] == null) D.rules[r.key] = r.def; });
    if (!D.story) D.story = JSON.parse(JSON.stringify(C.STORY));
    ['prologue', 'radio', 'ending'].forEach(k => { if (!Array.isArray(D.story[k])) D.story[k] = (C.STORY[k] || []).slice(); });
    D.districts = (D.districts || []).slice(0, C.MAX_DIST);
    D.weapons = (D.weapons || []).slice(0, C.MAX_WEAPONS);
    D.types = (D.types || []).slice(0, C.MAX_TYPES);
    D.jobs = (D.jobs || []).slice(0, C.MAX_JOBS);
    D.jobs.forEach(j => { if (j.type == null) j.type = 0; if (j.contact == null) j.contact = 0; });
    if (!D.police) D.police = JSON.parse(JSON.stringify(C.POLICE));
    if (!D.you) D.you = JSON.parse(JSON.stringify(C.YOU));
    if (!Array.isArray(D.cast) || !D.cast.length) D.cast = JSON.parse(JSON.stringify(C.CAST));
    D.cast = D.cast.slice(0, C.MAX_CAST);
    D.cast.forEach(c => { if (c.role == null) c.role = 0; if (c.line == null) c.line = ''; });
    if (!D.story.station) D.story.station = C.STORY.station;
    if (!Array.isArray(D.story.tracks)) D.story.tracks = (C.STORY.tracks || []).slice();
    D.streetEW = (D.streetEW || C.STREET_EW).slice(0, C.MAX_STREETS);
    D.streetNS = (D.streetNS || C.STREET_NS).slice(0, C.MAX_STREETS);
    if (!D.car) D.car = JSON.parse(JSON.stringify(C.CAR));
    if (!D.look) D.look = JSON.parse(JSON.stringify(C.LOOK));
    return D;
}

function richmondTab(main) {
    const C = NRRichmond64, D = richmondCfg(), box = el('div', { class: 'pane' });
    const touch = () => { dirty = true; rmapDraw(); };

    /* ---- helpers ---- */
    const num = (label, obj, key, lo, hi, step, title) => el('label', { title: title || '', style: 'margin-right:10px' }, label + ' ',
        el('input', { type: 'number', min: lo, max: hi, step: step || 1, value: obj[key], style: 'width:76px',
            oninput: e => { const v = +e.target.value; if (isFinite(v)) { obj[key] = Math.max(lo, Math.min(hi, v)); touch(); } } }));
    const text = (label, obj, key, max, wide) => el('label', { style: 'margin-right:10px' }, label + ' ',
        el('input', { value: obj[key] || '', maxlength: max, style: 'width:' + (wide ? 260 : 150) + 'px',
            oninput: e => { obj[key] = e.target.value.slice(0, max); dirty = true; } }));
    const pick = (label, obj, key, list, labelOf) => el('label', { style: 'margin-right:10px' }, label + ' ',
        el('select', { onchange: e => { obj[key] = +e.target.value; touch(); } },
            ...list.map((n, i) => { const o = el('option', { value: i }, labelOf ? labelOf(n, i) : n); if (+obj[key] === i) o.selected = true; return o; })));
    const colour = (label, obj, key) => el('label', { style: 'margin-right:6px' }, label + ' ',
        el('input', { type: 'color', value: C.hex(obj[key] | 0), style: 'width:40px;padding:0;height:24px',
            oninput: e => { obj[key] = C.pack(e.target.value); touch(); } }));
    const para = (label, obj, key, max) => el('label', { style: 'display:block;margin:4px 0' }, label,
        el('textarea', { rows: 2, style: 'width:100%', maxlength: max, oninput: e => { obj[key] = e.target.value.slice(0, max); dirty = true; } }, obj[key] || ''));
    /* one line per row: the story screens and the briefings are line lists, so a textarea is the natural editor */
    const paraLines = (label, obj, key, maxLines, maxLen, hint) => {
        const ta = el('textarea', { rows: Math.min(9, Math.max(3, (obj[key] || []).length + 1)), style: 'width:100%;font-family:ui-monospace,monospace',
            oninput: e => { const v = e.target.value.split('\n').slice(0, maxLines).map(s => s.slice(0, maxLen)); obj[key] = v; dirty = true; } });
        ta.value = (obj[key] || []).join('\n');
        return el('label', { style: 'display:block;margin:6px 0' }, label + (hint ? ' ' + el('span', { class: 'hint' }, hint) : ''), ta);
    };
    const addBtn = (list, max, copy, sel) => el('button', { class: 'mini', onclick: () => {
        if (list.length >= max) return notify('Richmond 64 carries ' + max + ' of these.');
        list.push(JSON.parse(JSON.stringify(copy))); if (sel) sel(list.length - 1); dirty = true; renderAll();
    } });
    const delBtn = (list, i, min, sel) => el('button', { class: 'mini alt', onclick: () => {
        if (list.length <= (min || 1)) return notify('Keep at least ' + (min || 1) + '.');
        list.splice(i, 1); if (sel) sel(Math.max(0, i - 1)); dirty = true; renderAll();
    } }, '−');

    /* ---- live city map: districts in the engine's order, then the runs ---- */
    const rmap = el('canvas', { width: 420, height: 420, class: 'pix', style: 'border-radius:10px;background:#101219' });
    const CELLS = 100;
    function rmapDraw() {
        const g = rmap.getContext('2d'), s = rmap.width / CELLS;
        g.fillStyle = '#101219'; g.fillRect(0, 0, rmap.width, rmap.height);
        /* the engine returns the FIRST district whose rectangle holds the cell, so paint the last one first */
        for (let i = D.districts.length - 1; i >= 0; i--) {
            const d = D.districts[i];
            g.fillStyle = C.hex(d.wall | 0);
            const x0 = Math.min(d.x0, d.x1), x1 = Math.max(d.x0, d.x1), y0 = Math.min(d.y0, d.y1), y1 = Math.max(d.y0, d.y1);
            g.fillRect(x0 * s, y0 * s, (x1 - x0) * s, (y1 - y0) * s);
        }
        /* the street grid every 6 cells, so you can see where the runs start and finish */
        g.strokeStyle = 'rgba(0,0,0,0.35)'; g.lineWidth = 1;
        for (let i = 0; i <= CELLS; i += 6) { g.beginPath(); g.moveTo(i * s, 0); g.lineTo(i * s, rmap.height); g.stroke(); g.beginPath(); g.moveTo(0, i * s); g.lineTo(rmap.width, i * s); g.stroke(); }
        D.jobs.forEach((j, k) => {
            const shake = (j.type | 0) === 1;
            if (!shake) {
                g.strokeStyle = 'rgba(255,255,255,0.45)'; g.setLineDash([3, 3]); g.beginPath();
                g.moveTo((j.px + .5) * s, (j.pz + .5) * s); g.lineTo((j.dx + .5) * s, (j.dz + .5) * s); g.stroke(); g.setLineDash([]);
            }
            /* a shakedown has no drop: one red ring where the police pick up the chase */
            g.fillStyle = shake ? '#3d7dff' : '#41d16a'; g.beginPath(); g.arc((j.px + .5) * s, (j.pz + .5) * s, shake ? 6 : 4, 0, 6.3); g.fill();
            if (!shake) { g.fillStyle = '#ffd24a'; g.beginPath(); g.arc((j.dx + .5) * s, (j.dz + .5) * s, 4, 0, 6.3); g.fill(); }
            g.fillStyle = '#fff'; g.font = '10px sans-serif'; g.fillText(String(k + 1), (j.px + .5) * s + 7, (j.pz + .5) * s - 4);
        });
    }

    box.append(el('h2', {}, 'Richmond 64'),
        el('p', { class: 'hint' }, 'A true-3D N64 getaway game: 1 km of Richmond, Kentucky, one car, ' + D.jobs.length + ' timed runs, five guns, crews that shoot back, a police force that reacts to speeding and bodies, and a street full of people from the studio\'s other games. ' +
            'Everything on this tab is stored in your project and packed into the game and the export patches it into the studio\'s Richmond 64 ROM. ' +
            'The map below is the city the engine builds: districts paint the ground in table order, the grid is a street every 6 cells (~60 m), green is where a run starts and gold is where it ends.'));

    /* ---- the game ---- */
    box.append(el('div', { class: 'row wrap' }, text('Title', D, 'title', 22, true),
        el('button', { class: 'go', onclick: exportRichmond64Rom }, '⬇ Export Richmond 64 ROM (.z64)'),
        el('button', { class: 'mini alt', onclick: () => { if (!confirm('Reset every Richmond 64 setting to the engine defaults?')) return; P.richmond64 = null; richmondCfg(); dirty = true; renderAll(); } }, 'Reset everything')));

    box.append(el('div', { class: 'gfxpanel', style: 'margin:10px 0' },
        el('div', { class: 'row wrap' }, rmap,
            el('div', { style: 'flex:1;min-width:220px' },
                el('h3', {}, 'The city at a glance'),
                el('p', { class: 'hint' }, D.districts.length + ' districts, ' + D.jobs.length + ' runs. The world is 100 x 100 cells of 10 m: 1 km either way. ' +
                    'A district row owns the rectangle it names until a row above it covers the same cells (the engine takes the first match), so put the small details above the big background ones.'),
                el('div', { class: 'row wrap' }, el('b', {}, 'Runs: '),
                    ...D.jobs.map((j, i) => el('span', { class: 'hint' }, (i + 1) + '. ' + (j.name || 'RUN') + '  '))),
                el('p', { class: 'hint' }, 'Handy starting points: downtown heavies 18–46 m, campus halls 9–17 m, south-end houses 6–11 m, the river as water, a park as open grass.')))));

    /* ---- districts ---- */
    const distPanel = el('div', { class: 'gfxpanel', style: 'margin:10px 0' }, el('h3', {}, 'Districts (' + D.districts.length + ' of ' + C.MAX_DIST + ')'));
    D.districts.forEach((d, i) => distPanel.append(el('div', { class: 'row wrap', style: 'align-items:center;border-top:1px solid #2226;padding:4px 0' },
        el('b', { style: 'min-width:20px' }, '#' + (i + 1)), text('Name', d, 'name', 15), pick('Kind', d, 'kind', C.KINDS),
        num('x0', d, 'x0', 0, 99), num('x1', d, 'x1', 1, 100), num('y0', d, 'y0', 0, 99), num('y1', d, 'y1', 1, 100),
        num('min h', d, 'hmin', 0, 60, 1, 'building height range in metres (0 = no buildings)'), num('max h', d, 'hmax', 0, 60),
        colour('wall', d, 'wall'), colour('roof', d, 'roof'), colour('trim', d, 'trim'), delBtn(D.districts, i, 1, null))));
    distPanel.append(addBtn(D.districts, C.MAX_DIST, D.districts[D.districts.length - 1] || C.DISTRICTS[0], null));
    box.append(distPanel);

    /* ---- streets ---- */
    const streetRow = (list, label) => el('div', { class: 'row wrap' }, el('b', { style: 'min-width:110px' }, label),
        ...list.map((s, i) => el('input', { value: s, maxlength: 15, style: 'width:110px', oninput: e => { list[i] = e.target.value.slice(0, 15); dirty = true; } })));
    box.append(el('div', { class: 'gfxpanel', style: 'margin:10px 0' }, el('h3', {}, 'Street names'),
        el('p', { class: 'hint' }, 'The HUD shows the cross street you are on. ' + C.MAX_STREETS + ' of each, 15 characters, generated in order across the map.'),
        streetRow(D.streetEW, 'East-west'), streetRow(D.streetNS, 'North-south')));

    /* ---- the car ---- */
    const car = D.car;
    box.append(el('div', { class: 'gfxpanel', style: 'margin:10px 0' }, el('h3', {}, 'Your getaway car'),
        el('p', { class: 'hint' }, 'The handling model is Get Away Drivers\': the nose and the direction of travel are separate angles, the tyres pull the travel line to the nose and the lateral grip is how far they can, so grip + lateral grip decide whether it drifts like a boat or bites like a race car.'),
        el('div', { class: 'row wrap' }, text('Name', car, 'name', 11),
            num('Top speed', car, 'vtop', 10, 90, 0.5, 'metres per second (44 m/s is about 98 mph)'),
            num('Accel', car, 'accel', 1, 40, 0.5, 'm/s² at rest'), num('Brake', car, 'brake', 1, 60, 0.5),
            num('Tyre grip', car, 'grip', 0.1, 4, 0.05, 'how fast the travel line is pulled back to the nose'),
            num('Lateral grip', car, 'amax', 5, 60, 1, 'cap on the sideways force: lower slides more'),
            num('Steering', car, 'steer', 0.3, 5, 0.05), num('Weight', car, 'mass', 0.2, 3, 0.05)),
        el('div', { class: 'row wrap' }, el('b', {}, 'Paint: '), colour('body', car, 'body'), colour('roof', car, 'roof'), colour('trim', car, 'trim'))));

    /* ---- guns ---- */
    const gunPanel = el('div', { class: 'gfxpanel', style: 'margin:10px 0' }, el('h3', {}, 'Guns (' + D.weapons.length + ' of ' + C.MAX_WEAPONS + ')'),
        el('p', { class: 'hint' }, 'The player starts each run with the first gun and picks up the next one per run. Crews carry whichever gun their crew type names, so keep at least one pistol-shaped gun first.'));
    D.weapons.forEach((w, i) => gunPanel.append(el('div', { class: 'row wrap', style: 'align-items:center;border-top:1px solid #2226;padding:4px 0' },
        el('b', { style: 'min-width:20px' }, '#' + (i + 1)), text('Name', w, 'name', 11),
        num('Damage', w, 'dmg', 0.1, 25, 0.1), num('Fire every', w, 'rate', 1, 200, 1, 'ticks of 1/60 s between shots'),
        num('Magazine', w, 'mag', 1, 200, 1), num('Reserve', w, 'reserve', 0, 999, 10), num('Spread', w, 'spread', 0, 0.6, 0.005, 'radians'),
        num('Pellets', w, 'pellets', 1, 30, 1), num('Range', w, 'range', 2, 120, 1, 'metres'), pick('Auto', w, 'auto', ['No', 'Yes']),
        num('Reload', w, 'reload', 1, 300, 4), delBtn(D.weapons, i, 1, null))));
    gunPanel.append(addBtn(D.weapons, C.MAX_WEAPONS, D.weapons[0] || C.WEAPONS[0], null));
    box.append(gunPanel);

    /* ---- crews ---- */
    const crewPanel = el('div', { class: 'gfxpanel', style: 'margin:10px 0' }, el('h3', {}, 'Crews (' + D.types.length + ' of ' + C.MAX_TYPES + ')'),
        el('p', { class: 'hint' }, 'Who comes after you. Health is in pistol hits, speed is metres per second, and accuracy is how much of their spread the auto-aim takes out.'));
    D.types.forEach((t, i) => crewPanel.append(el('div', { class: 'row wrap', style: 'align-items:center;border-top:1px solid #2226;padding:4px 0' },
        el('b', { style: 'min-width:20px' }, '#' + (i + 1)), text('Name', t, 'name', 9), num('Health', t, 'hp', 1, 300, 1),
        num('Speed', t, 'speed', 0.5, 12, 0.1), num('Range', t, 'range', 2, 120, 1), num('Fire every', t, 'rate', 1, 300, 1),
        num('Damage', t, 'dmg', 1, 100, 1), num('Pellets', t, 'pellets', 1, 20, 1), num('Accuracy %', t, 'acc', 0, 1, 0.05),
        num('Size', t, 'scale', 0.3, 2, 0.05), pick('Gun', t, 'gun', D.weapons, (w, k) => (k + 1) + '. ' + (w.name || 'gun')),
        colour('shirt', t, 'body'), colour('pants', t, 'pants'), colour('skin', t, 'skin'), colour('hair', t, 'hair'), delBtn(D.types, i, 1, null))));
    crewPanel.append(addBtn(D.types, C.MAX_TYPES, D.types[0] || C.TYPES[0], null));
    box.append(crewPanel);

    /* ---- jobs ---- */
    const jobPanel = el('div', { class: 'gfxpanel', style: 'margin:10px 0' }, el('h3', {}, 'Runs (' + D.jobs.length + ' of ' + C.MAX_JOBS + ')'),
        el('p', { class: 'hint' }, 'A getaway run: reach the pickup corner, then get to the drop before the clock runs out. A shakedown run starts with the police on you and is won by cooling the heat to ' +
            'zero (break line of sight and keep it) before the clock runs out. Corners are map cells (0–99) and the clock is seconds.'));
    D.jobs.forEach((j, i) => jobPanel.append(el('div', { style: 'border-top:1px solid #2226;padding:6px 0' },
        el('div', { class: 'row wrap', style: 'align-items:center' }, el('b', { style: 'min-width:20px' }, '#' + (i + 1)),
            text('Name', j, 'name', 9), pick('Type', j, 'type', C.JOB_KINDS), num('Pickup x', j, 'px', 0, 99), num('Pickup z', j, 'pz', 0, 99),
            num('Drop x', j, 'dx', 0, 99), num('Drop z', j, 'dz', 0, 99), num('Crew', j, 'enemies', 1, 40, 1, 'how many come after you on this run'),
            num('Seconds', j, 'seconds', 20, 600, 10),
            pick('Contact', j, 'contact', D.cast, (c, k) => (k + 1) + '. ' + (c.name || 'person')), delBtn(D.jobs, i, 1, null)),
        para('Briefing (shows on the story screen)', j, 'brief', C.BRIEF - 1))));
    jobPanel.append(addBtn(D.jobs, C.MAX_JOBS, D.jobs[D.jobs.length - 1] || C.JOBS[0], null));
    box.append(jobPanel);

    /* ---- police ---- */
    const POLICE_KEYS = C.RULES.filter(r => /^(cop_|heat_|bust_)/.test(r.key)).map(r => r.key);
    const pr = key => {
        const r = C.RULES.find(x => x.key === key);
        return el('div', { class: 'row wrap', style: 'align-items:center' }, el('span', { style: 'min-width:230px' }, r.name),
            num('', D.rules, r.key, r.min, r.max, r.step, r.key));
    };
    box.append(el('div', { class: 'gfxpanel', style: 'margin:10px 0' }, el('h3', {}, 'The police'),
        el('p', { class: 'hint' }, 'Heat is the whole pursuit: speeding and every crew member you drop raise it, breaking line of sight cools it, ' +
            'and the heat puts patrol cars on the street (none at all at 0, one per third of the bar, up to the car count). They chase along the grid, ' +
            'ram the car, and if one has you stopped inside the bust distance for the bust time, the run is over. Set patrol cars to 0 for a city with no police.'),
        el('div', { class: 'row wrap', style: 'align-items:center;margin-bottom:6px' }, el('b', {}, 'Patrol paint: '),
            colour('body', D.police, 'body'), colour('stripe', D.police, 'stripe'), colour('light', D.police, 'light'),
            el('span', { class: 'hint' }, ' the light bar swaps this colour with its red and blue reversed, so pick one warning colour.')),
        pr('cop_n'), pr('cop_speed'), pr('cop_accel'), pr('cop_hp'), pr('cop_ram'),
        pr('heat_speed'), pr('heat_rate'), pr('heat_kill'), pr('heat_cool'),
        pr('bust_time'), pr('bust_dist'), pr('heat_start')));

    /* ---- you: the driver ---- */
    box.append(el('div', { class: 'gfxpanel', style: 'margin:10px 0' }, el('h3', {}, 'Your driver'),
        el('p', { class: 'hint' }, 'You are a person in this city, not a camera: the name shows on the title screen ("AS ...") and these four colours are the body you walk around in when you leave the car.'),
        el('div', { class: 'row wrap' }, text('Name', D.you, 'name', 11),
            colour('shirt', D.you, 'body'), colour('pants', D.you, 'pants'), colour('skin', D.you, 'skin'), colour('hair', D.you, 'hair'))));

    /* ---- the people ---- */
    const castPanel = el('div', { class: 'gfxpanel', style: 'margin:10px 0' }, el('h3', {}, 'The people (' + D.cast.length + ' of ' + C.MAX_CAST + ')'),
        el('p', { class: 'hint' }, 'Characters from the studio\'s own games: the ICW roster, Bmac, the Moonlight Holler farm, the store. A Crowd person walks the sidewalks in the city and can be run over or shot (the city calls that heat); ' +
            'Crew only keeps them off the street, for a face that briefs runs. The line is what they say on their briefing screen. Every run picks one of these as its contact in the Runs panel. ' +
            'On the street they walk the sidewalks, turn the corner at some blocks instead of walking on, and stop at the kerb until the cross street is clear — the three crossing numbers are in Rules and numbers.'));
    D.cast.forEach((c, i) => castPanel.append(el('div', { class: 'row wrap', style: 'align-items:center;border-top:1px solid #2226;padding:4px 0' },
        el('b', { style: 'min-width:20px' }, '#' + (i + 1)), text('Name', c, 'name', 11),
        pick('Role', c, 'role', ['Crowd (walks the street)', 'Crew only']),
        colour('shirt', c, 'body'), colour('pants', c, 'pants'), colour('skin', c, 'skin'), colour('hair', c, 'hair'),
        el('label', { style: 'margin-right:6px' }, 'line ',
            el('input', { value: c.line || '', maxlength: C.CAST_LINE - 1, style: 'width:220px', oninput: e => { c.line = e.target.value.slice(0, C.CAST_LINE - 1); dirty = true; } })),
        delBtn(D.cast, i, 1, null))));
    castPanel.append(addBtn(D.cast, C.MAX_CAST, D.cast[D.cast.length - 1] || C.CAST[0], null));
    box.append(castPanel);

    /* ---- look ---- */
    const L = D.look;
    box.append(el('div', { class: 'gfxpanel', style: 'margin:10px 0' }, el('h3', {}, 'Look: the Bluegrass at dusk'),
        el('p', { class: 'hint' }, 'The sky is a two-colour gradient, fog is the colour distant buildings fade into (match it to the lower sky or the horizon shows a seam), and the road colours are per cell.'),
        el('div', { class: 'row wrap' }, colour('sky top', L, 'sky0'), colour('sky low', L, 'sky1'), colour('fog', L, 'fog'), colour('asphalt', L, 'road'),
            colour('sidewalk a', L, 'walkA'), colour('sidewalk b', L, 'walkB'), colour('grass', L, 'grass'), colour('water', L, 'water'), colour('lane paint', L, 'lane'),
            num('Fog density', L, 'fogk', 0, 0.06, 0.001, '0 is clear to the horizon, 0.03 is thick')))
    );

    /* ---- rules ---- */
    const rulePanel = el('div', { class: 'gfxpanel', style: 'margin:10px 0' }, el('h3', {}, 'Rules and numbers'),
        el('p', { class: 'hint' }, 'The handling, health, camera and scoring numbers that are not part of a table. Every one is live in the ROM. The police numbers live in the panel above.'));
    C.RULES.filter(r => POLICE_KEYS.indexOf(r.key) < 0).forEach(r => rulePanel.append(el('div', { class: 'row wrap', style: 'align-items:center' },
        el('span', { style: 'min-width:210px' }, r.name), num('', D.rules, r.key, r.min, r.max, r.step, r.key))));
    box.append(rulePanel);

    /* ---- story ---- */
    box.append(el('div', { class: 'gfxpanel', style: 'margin:10px 0' }, el('h3', {}, 'Story'),
        el('p', { class: 'hint' }, 'One line per row, 39 characters a line (the story screens show 38–39 in the narrow N64 text). A blank line is a gap.'),
        paraLines('Prologue (before the first run)', D.story, 'prologue', C.MAX_PROLOGUE, 39),
        paraLines('Radio barks (the crew talking during a run)', D.story, 'radio', C.MAX_RADIO, 39),
        paraLines('Ending (after the last run)', D.story, 'ending', C.MAX_ENDING, 39),
        el('div', { class: 'row wrap', style: 'margin-top:6px' }, text('Car radio station', D.story, 'station', 15, true)),
        paraLines('Radio tracks (the HUD shows one while you drive)', D.story, 'tracks', C.MAX_TRACKS, 39)));

    box.append(el('p', { class: 'hint' }, 'The export writes a .z64 with your city, car, guns, crews, runs, look, rules and story patched into the studio\'s Richmond 64 ROM. ' +
        'Open it in ares, Mupen64Plus or on an N64 flash cart. Data only: this machine has no N64 toolchain, so the engine itself is the prebuilt one the studio carries.'));
    main.append(box);
    rmapDraw();
}

async function exportRichmond64Rom() {
    try {
        const D = richmondCfg(), res = NRRichmond64.build(P);
        const out = NRKit.patchROM(await gunzipB64(ROMS.n64_richmond64), res.block);
        const vchk = NRVerify.rom(out.rom, { file: 'richmond64.z64' });
        const nm = ((P.meta && P.meta.title) || D.title || 'richmond64').replace(/\W+/g, '_');
        await download(nm + '.z64', out.rom, 'application/octet-stream');
        notify('Saved ' + nm + '.z64 (' + res.districts + ' districts, ' + res.jobs + ' runs, ' + Math.round(res.bytes / 1024) + ' KB of your data). ' +
            NRVerify.brief(vchk) + (vchk.ok ? '' : ' ' + vchk.errors.join(' ')) + ' Open it in ares, Mupen64Plus or on an N64 flash cart.');
    } catch (e) {
        const noSlot = /not a Notareal engine template/i.test(String(e.message));
        notify('Could not build the Richmond 64 ROM: ' + e.message +
            (noSlot ? ' — the Richmond 64 ROM in this bundle has no 64 KB data slot yet, so it cannot carry your game.' : ''));
    }
}
