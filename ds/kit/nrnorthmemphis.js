/* nrnorthmemphis.js - editable content and release data for MEMPHIS SIGIL: NORTH MEMPHIS (DS).
 *
 * The shipped DS game lives in ds/engine/northmemphis. This module is the browser-safe, no-code
 * description of that game: seven city districts, the eight producer-masters and their tapes,
 * the eight tape beats and music kits, the kill/record/press/sell loop and FEAR price table, the
 * five club/back-room venues, and the final burn-or-keep night at the Riverside warehouse.
 *
 * It also keeps the older data-only world3d API (areas/rivals/sigils, level, simulate) working,
 * because existing projects and tests still use that 3D sandbox level. New editor code uses the
 * release API:
 *
 *   H.defaults() / H.content(P) / H.set(P, c) / H.reset(P)
 *   H.fix(c) / H.validate(c) / H.stats(c)
 *   H.campaignRelease(c) / H.simulateRelease(c) / H.previewLevel(c)
 *   H.pack(c) / H.unpackPack(obj) / H.applyPack(P, obj)
 *
 * The content pack is JSON and round-trips in the editor. The DS engine currently reads its C
 * tables (masters.h, town_data.h, econ.c); importing a pack into the ROM is a separate engine step.
 */
(function (root) {
    'use strict';
    const node = typeof module !== 'undefined' && typeof require !== 'undefined';
    const H = {}; H.VER = 2;
    const clone = o => JSON.parse(JSON.stringify(o));
    const num = (v, d, lo, hi) => { const n = +v; return isFinite(n) ? Math.max(lo, Math.min(hi, n)) : d; };
    const flo = (v, d, lo, hi) => { const n = +v; return isFinite(n) ? Math.max(lo, Math.min(hi, n)) : d; };
    const txt = (v, n) => String(v == null ? '' : v).replace(/\s+/g, ' ').trim().slice(0, n);
    const slug = (v, fallback) => String(v == null ? '' : v).toLowerCase().replace(/[^a-z0-9_]/g, '').slice(0, 24) || fallback;
    const hex = v => /^#[0-9a-f]{6}$/i.test(v || '') ? String(v).toLowerCase() : '';

    H.KINDS = ['studio', 'hub', 'gig', 'battle', 'quest'];                 // legacy world3d areas
    H.OBJECTIVE_KINDS = ['track', 'seal'];
    H.KIT_NAMES = ['GRAVEYARD', 'CASSETTE', 'NORTHSIDE', 'CLUB'];
    H.TAPE_NAMES = ['CLEAN', 'WARM', 'WORN', 'RADIO', 'DEAD'];
    H.VENUE_KINDS = ['club', 'strip club', 'back room'];
    H.GEAR_NAMES = ['MIC', '4-TRACK', 'DRUM BOX', 'DUPLICATOR', 'CAR'];

    /* ---------------------------------------------------------------- look presets for the world3d preview */
    H.WORLDS = {
        memphis: { name: 'Memphis night', skyTop: '#140d24', skyBottom: '#54367a', ground: '#2f2a3a' },
        blacklight: { name: 'Blacklight club', skyTop: '#090a1a', skyBottom: '#2a1a5a', ground: '#231c34' },
        graveyard: { name: 'Graveyard dawn', skyTop: '#241b2e', skyBottom: '#8a5a62', ground: '#3a3a2e' }
    };
    const worldDefault = () => Object.assign({ preset: 'memphis', health: 100 }, H.WORLDS.memphis);
    const worldFix = w => {
        const o = w && typeof w === 'object' ? w : {}, preset = H.WORLDS[o.preset] ? o.preset : 'memphis', base = H.WORLDS[preset];
        return { preset, skyTop: hex(o.skyTop) || base.skyTop, skyBottom: hex(o.skyBottom) || base.skyBottom, ground: hex(o.ground) || base.ground, health: num(o.health, 100, 1, 100) };
    };

    /* ---------------------------------------------------------------- the real North Memphis DS game */
    const DISTRICTS = () => [
        { id: 'smokey', name: 'SMOKEY CITY', landmark: 'TAPE LAB and CRYSTAL PALACE', about: 'Home blocks: the always-open TAPE LAB, the CORNER STORE, SIGIL RECORDS and CRYSTAL PALACE.', links: ['frayser', 'raleigh', 'hyde'], spawn: { x: 0, z: 18 }, col: '#b08a3a' },
        { id: 'frayser', name: 'FRAYSER', landmark: 'THE PALOMINO and DICE HOUSE', about: 'A strip of motels, tape shops and funeral homes along Frayser Boulevard. The Palomino and the back-room dice game are here.', links: ['smokey'], spawn: { x: 0, z: -28 }, col: '#6a3a9a' },
        { id: 'raleigh', name: 'RALEIGH', landmark: 'JUKE JOINT and RALEIGH TAPES', about: 'A quiet strip mall parking lot on Austin Peay Highway with the Juke Joint live club.', links: ['smokey'], spawn: { x: 0, z: 28 }, col: '#3a7a8a' },
        { id: 'hyde', name: 'HYDE PARK', landmark: 'POKER ROOM and the Wolf River', about: 'The dead end at the bend of the Wolf River, with the River Market and the back-room poker table.', links: ['smokey', 'riverside'], spawn: { x: 26, z: 0 }, col: '#3a6a7a' },
        { id: 'whitehaven', name: 'WHITEHAVEN - FOUR CORNERS', landmark: 'Four Corners crossroads', about: 'The real Four Corners crossroads in Whitehaven: one lamp, chalk marks, a parked car and the producer garage.', links: ['riverside'], spawn: { x: 0, z: -28 }, col: '#8a4a3a' },
        { id: 'riverside', name: 'RIVERSIDE WAREHOUSES', landmark: 'Mystic Styles cross wall and the warehouse', about: 'Brick loading docks, robed watchers who scatter when you come close, and the Riverside warehouse that opens the final night.', links: ['hyde', 'whitehaven', 'pyramid'], spawn: { x: 26, z: 0 }, col: '#6a4a4a' },
        { id: 'pyramid', name: 'THE PYRAMID', landmark: 'The Pyramid and BASS PRO sign', about: 'A real destination down the river road: car park, fence, lit Pyramid cap and a sample spot with a unique hum.', links: ['riverside'], spawn: { x: 0, z: 28 }, col: '#7a6a4a' }
    ];

    const MASTERS = () => [
        { id: 'maniac', producer: 'THE MANIAC', tape: 'WORLD OF A PSYCHO 94', short: 'WORLD OF A PSYCHO', district: 'smokey', x: -12, z: -6 },
        { id: 'ramsey', producer: 'RAMSEY', tape: 'GOIN UNDERCOVER 94', short: 'GOIN UNDERCOVER', district: 'smokey', x: 14, z: 8 },
        { id: 'psycho', producer: 'PSYCHO', tape: 'THE RETURN OF PSYCHO 95', short: 'THE RETURN OF PSYCHO', district: 'frayser', x: -18, z: 6 },
        { id: 'ten', producer: 'TEN', tape: 'WANTED DEAD OR ALIVE 95', short: 'WANTED DEAD OR ALIVE', district: 'whitehaven', x: -10, z: -4 },
        { id: 'grimm', producer: 'LIL GRIMM', tape: 'THE SINGLE 95', short: 'THE SINGLE', district: 'raleigh', x: -14, z: -4 },
        { id: 'hoh', producer: 'HOH', tape: 'LIVIN IN A CASKET 95', short: 'LIVIN IN A CASKET', district: 'raleigh', x: 14, z: 6 },
        { id: 'tini', producer: 'TINI', tape: '19 TINI 5 95', short: '19 TINI 5', district: 'pyramid', x: -10, z: 4 },
        { id: 'nod', producer: 'N.O.D.', tape: 'NIGGAZ OF DESTRUCTION 96', short: 'NIGGAZ OF DESTRUCTION', district: 'hyde', x: 12, z: 6 }
    ];

    /* The eight master beats from studio.c beat_load(): BPM, kit, tape, groove, transpose and the
       chain pattern slots. Pattern numbers are 0..4 (A..E) and a chain can hold 1..16 slots. */
    const BEATS = () => [
        { master: 'maniac', name: 'WORLD OF A PSYCHO', bpm: 146, kit: 1, tape: 4, groove: 3, transpose: 0, chain: [0, 1, 0, 1] },
        { master: 'ramsey', name: 'GOIN UNDERCOVER', bpm: 138, kit: 2, tape: 1, groove: 5, transpose: 3, chain: [0, 1, 2, 1] },
        { master: 'psycho', name: 'RETURN OF PSYCHO', bpm: 142, kit: 3, tape: 3, groove: 7, transpose: 5, chain: [0, 1, 0, 2] },
        { master: 'ten', name: 'WANTED D.O.A.', bpm: 132, kit: 1, tape: 2, groove: 2, transpose: 7, chain: [0, 1, 1, 0] },
        { master: 'grimm', name: 'THE SINGLE', bpm: 158, kit: 0, tape: 4, groove: 6, transpose: -2, chain: [0, 2, 1, 2] },
        { master: 'hoh', name: 'LIVIN IN A CASKET', bpm: 144, kit: 2, tape: 1, groove: 4, transpose: 0, chain: [0, 1, 0, 3] },
        { master: 'tini', name: '19 TINI 5', bpm: 136, kit: 1, tape: 2, groove: 8, transpose: -5, chain: [0, 1, 2, 0] },
        { master: 'nod', name: 'NIGGAZ OF DESTRUCTION', bpm: 140, kit: 3, tape: 0, groove: 1, transpose: -3, chain: [0, 2, 0, 1] }
    ];

    const LOOP = () => ({
        plainPrice: 15,
        cursedBase: 15,
        maxSampleValue: 9,
        fearThresholds: [2, 4, 7, 10, 14],
        fearPricePct: [100, 125, 150, 200, 250, 300],
        gearPrices: [80, 150, 120, 200, 300],
        heatPerCursedSale: 1,
        startMoney: 120,
        startHealth: 100,
        sampleKinds: ['NONE', 'LAST VERSE', 'TRAIN', 'SIREN', 'RAIN', 'CANDLE', 'PYRAMID', 'SHOT', 'GRUNT', 'SCREAM', 'GURGLE', 'COUGH', 'WAIL', 'YELP', 'THUD', 'GASP']
    });

    const VENUES = () => [
        { id: 'crystal', name: 'CRYSTAL PALACE', district: 'smokey', kind: 'club', room: 30, game: 0, door: { x: -16, z: -9.1 }, about: 'Live night club: dancers, DJ, bar and a crowd that buys dubs.' },
        { id: 'palomino', name: 'THE PALOMINO', district: 'frayser', kind: 'strip club', room: 13, game: 0, door: { x: 18, z: 11.1 }, about: 'Strip club with a pole, stage tips, private lap dance and a live crowd.' },
        { id: 'juke', name: 'JUKE JOINT', district: 'raleigh', kind: 'club', room: 30, game: 0, door: { x: 18, z: 11.1 }, about: 'Raleigh live club: jook, bounce and reggaeton on the floor after dark.' },
        { id: 'dice', name: 'DICE HOUSE', district: 'frayser', kind: 'back room', room: 0, game: 0, door: { x: -25, z: 11.1 }, about: 'Back-room dice game: $10 a roll.' },
        { id: 'poker', name: 'POKER ROOM', district: 'hyde', kind: 'back room', room: 0, game: 1, door: { x: -23, z: 6.7 }, about: 'Back-room five-card draw poker: $10 a hand.' }
    ];

    const ENDING = () => ({
        finalDistrict: 'riverside',
        venue: 'RIVERSIDE WAREHOUSE',
        requiredMasters: 8,
        burn: { title: 'THE TRUTH', about: 'Burn the eight masters. FEAR falls, the block goes quiet and the hustle ends.', fear: 0, heat: 0, pricePct: 100, streetChange: 'quiet streets, clean mix, no curse premium' },
        keep: { title: 'THE GAME GOES ON', about: 'Keep the tapes in circulation. FEAR stays high and the cursed dub price stays at its peak.', fear: 5, heat: 3, pricePct: 300, streetChange: 'high fear, 3x dub price, the legend keeps paying' }
    });

    /* ---------------- legacy world3d content (kept for existing projects and tests) ---------------- */
    const AREAS = () => [
        { id: 'studio', name: 'The Underground Studio', about: 'Home base: write and edit beats, record the mixtape, keep the rack.', kind: 'studio', open: 0, sigil: '', pay: 0, col: '#5a4a8a', final: false, objective: { kind: '', name: '' } },
        { id: 'strip', name: 'The Strip', about: 'Hub: producers, errands, equipment and the people who book shows.', kind: 'hub', open: 0, sigil: '', pay: 0, col: '#b08a3a', final: false, objective: { kind: 'track', name: 'Track 1 - Strip Sessions' } },
        { id: 'club', name: 'The Blacklight Club', about: 'Saturday DJ gigs: pick three tracks and read the crowd for cash and respect.', kind: 'gig', open: 0, sigil: '', pay: 90, col: '#6a3a9a', final: false, objective: { kind: 'track', name: 'Track 2 - Blacklight Nights' } },
        { id: 'graveyard', name: 'The Graveyard', about: 'Secrets and hidden sigils; the tape sounds different after midnight.', kind: 'quest', open: 0, sigil: '', pay: 0, col: '#6a7a4a', final: false, objective: { kind: 'track', name: 'Track 3 - Bones and Tape' } },
        { id: 'chapel', name: 'The Chapel', about: 'Lore, rare presets and story events behind the organ.', kind: 'quest', open: 0, sigil: '', pay: 0, col: '#9a8a5a', final: false, objective: { kind: 'track', name: 'Track 4 - Organ Loft' } },
        { id: 'rooftop', name: 'Rooftop Cypher', about: 'Open-air battles over the city; the crowd wants bass and percussion.', kind: 'battle', open: 12, sigil: '', pay: 0, col: '#8a4a3a', final: false, objective: { kind: 'track', name: 'Track 5 - Rooftop Cypher' } },
        { id: 'radio', name: 'The Radio Tower', about: 'Dead air, old transmitters and the frequency nobody is supposed to find.', kind: 'quest', open: 20, sigil: '', pay: 0, col: '#4a6a7a', final: false, objective: { kind: 'track', name: 'Track 6 - Dead Frequency' } },
        { id: 'north', name: 'North Memphis', about: 'The main storyline: the last battle, where every sigil is checked.', kind: 'battle', open: 40, sigil: 'sixfold_seal', pay: 0, col: '#3a2a4a', final: true, objective: { kind: 'seal', name: 'The Sixth Seal - final track' } }
    ];
    const RIVALS = () => [
        { id: 'phantom', name: 'DJ Phantom', area: 'graveyard', style: 'horror samples, distorted drums', reward: { cash: 120, respect: 8 }, sigil: '', look: 'man_old', sex: 'm', role: 'stand', body: 'tall', outfit: 'shirt' },
        { id: 'reverend', name: 'The Reverend', area: 'chapel', style: 'organ, slow beats', reward: { cash: 100, respect: 8 }, sigil: '', look: 'man_old', sex: 'm', role: 'stand', body: 'average', outfit: 'suit' },
        { id: 'cemetery', name: "Lil' Cemetery", area: 'rooftop', style: 'heavy bass and percussion', reward: { cash: 140, respect: 10 }, sigil: 'serpent_groove', look: 'boy', sex: 'm', role: 'stand', body: 'short', outfit: 'tshirt' },
        { id: 'ghost', name: 'The Memphis Ghost', area: 'club', style: 'tape-worn, soulful textures', reward: { cash: 180, respect: 14 }, sigil: 'sixfold_seal', look: 'man_guard', sex: 'm', role: 'stand', body: 'athletic', outfit: 'suit' },
        { id: 'static', name: 'DJ Static', area: 'radio', style: 'noise, radio static, broken tape', reward: { cash: 160, respect: 12 }, sigil: 'dead_frequency', look: 'man_worker', sex: 'm', role: 'stand', body: 'slim', outfit: 'shirt' },
        { id: 'warden', name: 'The Warden', area: 'north', style: 'everything at once', reward: { cash: 260, respect: 20 }, sigil: 'sixfold_seal', look: 'man_guard', sex: 'm', role: 'stand', body: 'heavy', outfit: 'suit' }
    ];
    const SIGILS = () => [
        { id: 'grave_mark', name: 'Grave Mark', unlocks: 'Distorted drum kit, Graveyard Growl bass', how: 'Cemetery quest', place: 'The Graveyard' },
        { id: 'red_eye', name: 'Red Eye', unlocks: 'Horror and ambient samples, Chapel Choir', how: 'Chapel quest', place: 'The Chapel' },
        { id: 'sixfold_seal', name: 'The Sixfold Seal', unlocks: 'The sixth instrument layer: a second keys part', how: 'Beat The Memphis Ghost at the club', place: 'The Blacklight Club' },
        { id: 'black_candle', name: 'Black Candle', unlocks: 'Ambient and pad presets', how: 'Club reputation milestone (30 respect)', place: 'The Blacklight Club' },
        { id: 'serpent_groove', name: 'Serpent Groove', unlocks: 'Funk bass, Serpent kit, Funk Clav', how: 'Win a beat battle', place: 'The Strip' },
        { id: 'dead_frequency', name: 'Dead Frequency', unlocks: 'Radio Static and Dead Frequency tape', how: 'Hidden studio quest', place: 'The Underground Studio' }
    ];

    H.defaults = () => ({
        ver: H.VER,
        world: worldDefault(),
        districts: DISTRICTS(), masters: MASTERS(), beats: BEATS(), loop: LOOP(), venues: VENUES(), ending: ENDING(),
        /* legacy fields for the data-only world3d sandbox */
        areas: AREAS(), rivals: RIVALS(), sigils: SIGILS()
    });

    const list = (v, d) => Array.isArray(v) ? v : d;

    H.fix = c => {
        const d = H.defaults(), o = c && typeof c === 'object' ? clone(c) : {};
        const out = { ver: H.VER, world: worldFix(o.world) };

        /* ---- real North Memphis content ---- */
        const srcDist = list(o.districts, d.districts);
        out.districts = srcDist.map((x, i) => {
            const a = x && typeof x === 'object' ? x : {}, sp = a.spawn || {};
            return {
                id: slug(a.id, 'district' + (i + 1)),
                name: txt(a.name, 32) || 'District ' + (i + 1),
                landmark: txt(a.landmark, 64) || 'Street corner',
                about: txt(a.about, 160),
                links: Array.isArray(a.links) ? a.links.map(v => slug(v, '')).filter(Boolean) : (d.districts.find(q => q.id === (a.id || '')) || {}).links || [],
                spawn: { x: flo(sp.x, 0, -38, 38), z: flo(sp.z, 0, -38, 38) },
                col: hex(a.col) || '#5a4a8a'
            };
        });
        const distIds = new Set(out.districts.map(x => x.id));
        out.districts.forEach((x, i) => {
            x.links = [...new Set(x.links)].filter(id => id !== x.id && distIds.has(id));
            if (!x.links.length && out.districts.length > 1) {
                const fallback = d.districts.find(q => q.id === x.id);
                if (fallback) x.links = fallback.links.filter(id => distIds.has(id));
            }
        });

        const srcMasters = list(o.masters, d.masters);
        out.masters = srcMasters.map((x, i) => {
            const a = x && typeof x === 'object' ? x : {};
            return {
                id: slug(a.id, 'master' + (i + 1)),
                producer: txt(a.producer, 28) || 'PRODUCER ' + (i + 1),
                tape: txt(a.tape, 48) || 'NEW TAPE',
                short: txt(a.short, 32) || 'NEW TAPE',
                district: slug(a.district, ''),
                x: flo(a.x, 0, -38, 38), z: flo(a.z, 0, -38, 38)
            };
        });
        out.masters.forEach((m, i) => {
            if (!distIds.has(m.district)) m.district = out.districts.length ? out.districts[0].id : '';
        });

        const srcBeats = list(o.beats, d.beats);
        out.beats = srcBeats.map((x, i) => {
            const a = x && typeof x === 'object' ? x : {}, dm = d.beats[i] || d.beats[0];
            const chain = Array.isArray(a.chain) ? a.chain.map(v => num(v, 0, 0, 4)).slice(0, 16) : dm.chain.slice();
            return {
                master: slug(a.master, ''),
                name: txt(a.name, 32) || (out.masters[i] ? out.masters[i].short : 'NEW BEAT'),
                bpm: num(a.bpm, dm.bpm, 40, 240),
                kit: num(a.kit, dm.kit, 0, H.KIT_NAMES.length - 1),
                tape: num(a.tape, dm.tape, 0, H.TAPE_NAMES.length - 1),
                groove: num(a.groove, dm.groove, 0, 35),
                transpose: num(a.transpose, dm.transpose, -12, 12),
                chain: chain.length ? chain : [0, 1, 0, 1]
            };
        });
        const masterIds = new Set(out.masters.map(m => m.id));
        out.beats.forEach(b => {
            if (!masterIds.has(b.master)) b.master = out.masters.length ? out.masters[0].id : '';
            while (b.chain.length < 1) b.chain.push(0);
        });

        const lp = o.loop && typeof o.loop === 'object' ? o.loop : {}, dl = d.loop;
        const arrN = (v, dn, n, lo, hi) => { const a = Array.isArray(v) ? v.slice(0, n) : dn.slice(); while (a.length < n) a.push(dn[a.length]); return a.map((x, i) => num(x, dn[i], lo, hi)); };
        out.loop = {
            plainPrice: num(lp.plainPrice, dl.plainPrice, 1, 999),
            cursedBase: num(lp.cursedBase, dl.cursedBase, 1, 999),
            maxSampleValue: num(lp.maxSampleValue, dl.maxSampleValue, 1, 20),
            fearThresholds: arrN(lp.fearThresholds, dl.fearThresholds, 5, 1, 999),
            fearPricePct: arrN(lp.fearPricePct, dl.fearPricePct, 6, 50, 999),
            gearPrices: arrN(lp.gearPrices, dl.gearPrices, H.GEAR_NAMES.length, 0, 9999),
            heatPerCursedSale: num(lp.heatPerCursedSale, dl.heatPerCursedSale, 0, 5),
            startMoney: num(lp.startMoney, dl.startMoney, 0, 99999),
            startHealth: num(lp.startHealth, dl.startHealth, 1, 100),
            sampleKinds: Array.isArray(lp.sampleKinds) ? lp.sampleKinds.map(x => txt(x, 24)).slice(0, 32) : dl.sampleKinds.slice()
        };
        if (!out.loop.sampleKinds.length) out.loop.sampleKinds = dl.sampleKinds.slice();

        const srcVenues = list(o.venues, d.venues);
        out.venues = srcVenues.map((x, i) => {
            const a = x && typeof x === 'object' ? x : {}, door = a.door || {};
            return {
                id: slug(a.id, 'venue' + (i + 1)),
                name: txt(a.name, 32) || 'VENUE ' + (i + 1),
                district: slug(a.district, ''),
                kind: H.VENUE_KINDS.includes(a.kind) ? a.kind : 'club',
                room: num(a.room, 0, 0, 30),
                game: num(a.game, 0, 0, 15),
                door: { x: flo(door.x, 0, -38, 38), z: flo(door.z, 0, -38, 38) },
                about: txt(a.about, 140)
            };
        });
        out.venues.forEach(v => { if (!distIds.has(v.district)) v.district = out.districts.length ? out.districts[0].id : ''; });

        const en = o.ending && typeof o.ending === 'object' ? o.ending : {}, de = d.ending;
        const side = (s, ds) => {
            const a = s && typeof s === 'object' ? s : {};
            return {
                title: txt(a.title, 32) || ds.title,
                about: txt(a.about, 140) || ds.about,
                fear: num(a.fear, ds.fear, 0, 5),
                heat: num(a.heat, ds.heat, 0, 5),
                pricePct: num(a.pricePct, ds.pricePct, 100, 300),
                streetChange: txt(a.streetChange, 80) || ds.streetChange
            };
        };
        out.ending = {
            finalDistrict: slug(en.finalDistrict, ''),
            venue: txt(en.venue, 32) || de.venue,
            requiredMasters: num(en.requiredMasters, de.requiredMasters, 1, 16),
            burn: side(en.burn, de.burn),
            keep: side(en.keep, de.keep)
        };
        if (!distIds.has(out.ending.finalDistrict)) out.ending.finalDistrict = distIds.has('riverside') ? 'riverside' : (out.districts[0] ? out.districts[0].id : '');

        /* ---- legacy world3d fields (unchanged behaviour) ---- */
        out.areas = list(o.areas, d.areas).map((a, i) => ({
            id: txt(a.id || 'area' + i, 24).replace(/[^a-z0-9_]/gi, '') || 'area' + i,
            name: txt(a.name, 28) || 'Area ' + (i + 1),
            about: txt(a.about, 140),
            kind: H.KINDS.includes(a.kind) ? a.kind : 'hub',
            open: num(a.open, 0, 0, 999),
            sigil: txt(a.sigil, 24),
            pay: num(a.pay, 0, 0, 9999),
            col: /^#[0-9a-f]{6}$/i.test(a.col || '') ? a.col : '#5a4a8a', skin: txt(a.skin, 32) || 'plain', poster: txt(a.poster, 32), roof: txt(a.roof, 32),
            final: !!a.final,
            objective: { kind: H.OBJECTIVE_KINDS.includes((a.objective || {}).kind) ? a.objective.kind : '', name: txt((a.objective || {}).name, 40) }
        }));
        out.rivals = list(o.rivals, d.rivals).map((r, i) => {
            const rw = r.reward || {};
            return {
                id: txt(r.id || 'rival' + i, 24).replace(/[^a-z0-9_]/gi, '') || 'rival' + i,
                name: txt(r.name, 28) || 'Rival ' + (i + 1),
                area: txt(r.area, 24),
                style: txt(r.style, 80),
                reward: { cash: num(rw.cash, 0, 0, 9999), respect: num(rw.respect, 0, 0, 999) },
                sigil: txt(r.sigil, 24),
                look: txt(r.look, 24) || ['man_old', 'woman_red', 'man_blue', 'man_guard', 'woman_green', 'man_worker'][i % 6],
                sex: r.sex === 'f' ? 'f' : 'm', role: txt(r.role, 16) || 'stand',
                body: txt(r.body, 16) || 'average', outfit: txt(r.outfit, 16) || 'tshirt'
            };
        });
        out.sigils = list(o.sigils, d.sigils).map((s, i) => ({ id: txt(s.id || 'sigil' + i, 24).replace(/[^a-z0-9_]/gi, '') || 'sigil' + i, name: txt(s.name, 28) || 'Sigil ' + (i + 1), unlocks: txt(s.unlocks, 120), how: txt(s.how, 120), place: txt(s.place, 40) }));
        const uid = (arr, key) => { const seen = new Set(); arr.forEach((x, i) => { if (seen.has(x[key])) x[key] = x[key] + '_' + (i + 1); seen.add(x[key]); }); };
        uid(out.districts, 'id'); uid(out.masters, 'id'); uid(out.venues, 'id');
        uid(out.areas, 'id'); uid(out.rivals, 'id'); uid(out.sigils, 'id');
        const areaIds = new Set(out.areas.map(a => a.id)), sigilIds = new Set(out.sigils.map(s => s.id));
        out.areas.forEach(a => { if (a.sigil && !sigilIds.has(a.sigil)) a.sigil = ''; });
        out.rivals.forEach(r => { if (r.area && !areaIds.has(r.area)) r.area = out.areas.length ? out.areas[0].id : ''; if (r.sigil && !sigilIds.has(r.sigil)) r.sigil = ''; });
        return out;
    };

    H.content = P => { const c = P && P.sixthseal && P.sixthseal.content; return c ? H.fix(c) : H.defaults(); };
    H.set = (P, c) => { if (!P.sixthseal) P.sixthseal = {}; P.sixthseal.content = H.fix(c); return P.sixthseal.content; };
    H.reset = P => { if (P.sixthseal) delete P.sixthseal.content; return H.defaults(); };

    H.validate = c => {
        const C = H.fix(c), errors = [], warnings = [];
        /* legacy checks (existing world3d projects/tests rely on these) */
        if (!C.areas.length) errors.push('North Memphis needs at least one area.');
        if (!C.rivals.length) errors.push('North Memphis needs at least one rival.');
        const sigilIds = new Set(C.sigils.map(s => s.id));
        C.areas.forEach(a => {
            if (a.sigil && !sigilIds.has(a.sigil)) warnings.push(a.name + ' needs a sigil that does not exist.');
            if (a.kind !== 'studio' && !a.objective.name) warnings.push(a.name + ' has no track or seal to collect.');
        });
        C.rivals.forEach(r => { if (!C.areas.some(a => a.id === r.area)) warnings.push(r.name + ' has no area.'); });
        const finals = C.areas.filter(a => a.final);
        if (finals.length > 1) warnings.push('More than one final area: the first one ends the campaign.');
        if (!finals.length) warnings.push('No area is marked final: the last battle area ends the campaign.');
        if (!C.areas.some(a => a.kind === 'gig')) warnings.push('No gig area: DJ gigs cannot be played anywhere.');
        if (!C.areas.some(a => a.kind === 'studio')) warnings.push('No studio area: there is nowhere to make beats.');

        /* real North Memphis release checks */
        if (!C.districts.length) errors.push('North Memphis needs at least one district.');
        else {
            const ids = new Set(C.districts.map(x => x.id));
            C.districts.forEach(d => {
                if (!d.landmark) warnings.push(d.name + ' has no landmark.');
                if (C.districts.length > 1 && !d.links.length) warnings.push(d.name + ' has no road link.');
                (d.links || []).forEach(l => { if (!ids.has(l)) warnings.push(d.name + ' links to a district that does not exist: ' + l + '.'); });
            });
            const seen = new Set([C.districts[0].id]), stack = [C.districts[0].id];
            while (stack.length) { const cur = stack.pop(); (C.districts.find(x => x.id === cur) || { links: [] }).links.forEach(l => { if (ids.has(l) && !seen.has(l)) { seen.add(l); stack.push(l); } }); }
            C.districts.forEach(d => { if (!seen.has(d.id)) warnings.push(d.name + ' cannot be reached from ' + C.districts[0].name + ' by road.'); });
        }
        if (C.masters.length !== 8) warnings.push('North Memphis has ' + C.masters.length + ' masters; the story needs 8.');
        const masterIds = new Set(C.masters.map(m => m.id));
        C.masters.forEach(m => {
            if (!C.districts.some(d => d.id === m.district)) warnings.push(m.producer + ' has no district.');
            if (!C.beats.some(b => b.master === m.id)) warnings.push(m.producer + ' has no unlocked beat.');
            if (!m.tape || !m.short) warnings.push(m.producer + ' needs a tape title and short name.');
        });
        if (C.beats.length !== 8) warnings.push('North Memphis has ' + C.beats.length + ' master beats; the game ships 8.');
        C.beats.forEach(b => {
            if (!masterIds.has(b.master)) warnings.push(b.name + ' is not tied to a master.');
            if (b.bpm < 40 || b.bpm > 240) errors.push(b.name + ' BPM must be 40 to 240.');
            if (b.kit < 0 || b.kit >= H.KIT_NAMES.length) errors.push(b.name + ' uses an unknown kit.');
            if (b.tape < 0 || b.tape >= H.TAPE_NAMES.length) errors.push(b.name + ' uses an unknown tape colour.');
            if (b.groove < 0 || b.groove > 35) errors.push(b.name + ' groove must be 0 to 35.');
            if (!b.chain.length || b.chain.length > 16) errors.push(b.name + ' chain must hold 1 to 16 patterns.');
            if (b.chain.some(v => v < 0 || v > 4)) errors.push(b.name + ' chain patterns must be 0 to 4 (A to E).');
        });
        const ft = C.loop.fearThresholds, fp = C.loop.fearPricePct;
        for (let i = 1; i < ft.length; i++) if (ft[i] <= ft[i - 1]) errors.push('FEAR sale thresholds must go up: step ' + (i + 1) + ' is not higher than step ' + i + '.');
        for (let i = 1; i < fp.length; i++) if (fp[i] < fp[i - 1]) errors.push('FEAR price steps must not go down: step ' + (i + 1) + ' is lower than step ' + i + '.');
        if (C.loop.plainPrice < 1 || C.loop.cursedBase < 1) errors.push('Dub prices must be at least $1.');
        const roomUse = new Map();
        C.venues.forEach(v => {
            if (!C.districts.some(d => d.id === v.district)) warnings.push(v.name + ' has no district.');
            if (v.kind === 'back room') { if (v.game < 0) errors.push(v.name + ' needs a game number (0 dice, 1 poker).'); }
            else if (v.room < 1 || v.room > 30) errors.push(v.name + ' room id must be 1 to 30.');
            const key = (v.kind === 'back room' ? 'game:' + v.game : 'room:' + v.room) + '@' + v.district;
            if (roomUse.has(key)) warnings.push(v.name + ' shares ' + key + ' with ' + roomUse.get(key) + '.'); else roomUse.set(key, v.name);
        });
        if (!C.venues.some(v => v.kind === 'club')) warnings.push('No live club: club shows cannot be played.');
        if (!C.venues.some(v => v.kind === 'back room')) warnings.push('No back room: dice or poker has nowhere to open.');
        if (!C.districts.some(d => d.id === C.ending.finalDistrict)) errors.push('The final night needs a district.');
        if (!C.ending.venue) errors.push('The final night needs a warehouse or venue name.');
        ['burn', 'keep'].forEach(k => {
            const s = C.ending[k];
            if (!s.title || !s.about) errors.push('The ' + k + ' ending needs a title and a line of action.');
            if (s.fear < 0 || s.fear > 5) errors.push('The ' + k + ' ending FEAR must be 0 to 5.');
            if (s.pricePct < 100 || s.pricePct > 300) errors.push('The ' + k + ' ending price must be 100 to 300 percent.');
        });
        return { errors, warnings };
    };

    H.stats = content => {
        const C = H.fix(content), r = H.simulateRelease(C), v = H.validate(C);
        return {
            /* new release counts */
            districts: C.districts.length, masters: C.masters.length, beats: C.beats.length, venues: C.venues.length,
            clubs: C.venues.filter(x => x.kind !== 'back room').length, backRooms: C.venues.filter(x => x.kind === 'back room').length,
            endings: 2, sprints: r.steps.length, releaseOk: r.ok, warnings: v.warnings.length, errors: v.errors.length,
            /* legacy world3d counts */
            areas: C.areas.length, gigs: C.areas.filter(a => a.kind === 'gig').length, rivals: C.rivals.length, sigils: C.sigils.length,
            objectives: C.areas.filter(a => a.objective.name).length, gates: C.areas.filter(a => a.open > 0 || a.sigil).length
        };
    };

    /* ---------------- release campaign: all 8 masters reached on the road, all beats unlocked, final night + both endings ---------------- */
    H.campaignRelease = content => {
        const C = H.fix(content), start = C.districts[0] || null;
        const reached = new Set(), order = [], stack = start ? [start.id] : [];
        const byId = new Map(C.districts.map(d => [d.id, d]));
        if (start) reached.add(start.id);
        while (stack.length) {
            const id = stack.shift(); if (!reached.has(id)) reached.add(id); order.push(id);
            const d = byId.get(id); if (!d) continue;
            d.links.forEach(l => { if (reached.has(l)) return; reached.add(l); stack.push(l); });
        }
        const masterRows = C.masters.map((m, i) => {
            const beat = C.beats.find(b => b.master === m.id) || C.beats[i] || null;
            const d = byId.get(m.district) || null;
            return { id: m.id, producer: m.producer, tape: m.tape, short: m.short, district: m.district, districtName: d ? d.name : 'missing district', x: m.x, z: m.z, beat: beat ? clone(beat) : null, reachable: !!(d && reached.has(m.district)) };
        });
        const missingMasters = masterRows.filter(m => !m.reachable).map(m => m.producer);
        const missingBeats = masterRows.filter(m => !m.beat).map(m => m.producer);
        const finalOk = !!C.ending.finalDistrict && reached.has(C.ending.finalDistrict);
        return {
            startDistrict: start ? start.id : null, districtOrder: order, reached: [...reached],
            masters: masterRows, beats: clone(C.beats), venues: clone(C.venues), ending: clone(C.ending),
            finalDistrict: C.ending.finalDistrict, finalVenue: C.ending.venue, finalOk,
            missingMasters, missingBeats,
            objectives: masterRows.length + C.venues.length + 1,
            ok: C.masters.length === 8 && masterRows.every(m => m.reachable && m.beat) && finalOk
        };
    };

    H.simulateRelease = content => {
        const C = H.fix(content), camp = H.campaignRelease(C), steps = [], state = { districts: [], masters: [], beats: [], venues: [], ending: false, burn: false, keep: false };
        const stuck = [];
        for (const id of camp.districtOrder) {
            const d = C.districts.find(x => x.id === id); if (!d) continue;
            state.districts.push(id); steps.push({ what: 'district', district: id, name: d.name, landmark: d.landmark });
            for (const v of C.venues.filter(x => x.district === id)) { state.venues.push(v.id); steps.push({ what: 'venue', district: id, venue: v.id, name: v.name, room: v.room, game: v.game }); }
            for (const m of camp.masters.filter(x => x.district === id)) {
                if (!m.beat) { stuck.push({ what: 'master', name: m.producer, why: 'no beat is tied to this master' }); continue; }
                state.masters.push(m.id); state.beats.push(m.beat.name);
                steps.push({ what: 'master', order: state.masters.length, district: id, master: m.id, producer: m.producer, tape: m.tape, beat: m.beat.name, bpm: m.beat.bpm });
            }
        }
        for (const m of camp.masters) {
            if (!m.reachable) stuck.push({ what: 'master', name: m.producer, why: 'its district has no road from ' + (C.districts[0] ? C.districts[0].name : 'the start') });
            if (!m.beat) stuck.push({ what: 'beat', name: m.producer, why: 'no master beat is tied to this master' });
        }
        if (C.masters.length !== 8) stuck.push({ what: 'story', name: 'Masters', why: 'the story needs exactly 8 masters (found ' + C.masters.length + ')' });
        const need = C.ending.requiredMasters;
        if (state.masters.length >= C.masters.length && C.masters.length > 0 && state.masters.length >= need && camp.finalOk && C.ending.venue) {
            state.ending = true;
            steps.push({ what: 'final', district: C.ending.finalDistrict, venue: C.ending.venue, masters: state.masters.length });
            if (C.ending.burn.title && C.ending.burn.about) { state.burn = true; steps.push({ what: 'ending', choice: 'burn', title: C.ending.burn.title, fear: C.ending.burn.fear, pricePct: C.ending.burn.pricePct }); }
            if (C.ending.keep.title && C.ending.keep.about) { state.keep = true; steps.push({ what: 'ending', choice: 'keep', title: C.ending.keep.title, fear: C.ending.keep.fear, pricePct: C.ending.keep.pricePct }); }
        } else if (!camp.finalOk) {
            stuck.push({ what: 'final night', name: C.ending.venue || 'Final night', why: 'the final district (' + (C.ending.finalDistrict || 'none') + ') is not reachable from the start' });
        } else if (state.masters.length < need || state.masters.length < C.masters.length) {
            stuck.push({ what: 'final night', name: C.ending.venue || 'Final night', why: 'only ' + state.masters.length + ' of ' + Math.max(need, C.masters.length) + ' masters can be reached' });
        }
        const ok = C.masters.length === 8 && state.masters.length === 8 && !!state.ending && state.burn && state.keep && camp.finalOk && !stuck.length;
        return { ok, steps, state, stuck, objectives: camp.objectives, order: state.masters.slice() };
    };

    /* ---------------- content pack (.nmpack.json): save, validate, reload and apply in the editor ---------------- */
    H.PACK_FORMAT = 'north-memphis-content-pack';
    H.PACK_VERSION = 2;
    H.pack = content => {
        const C = H.fix(content), v = H.validate(C);
        return {
            format: H.PACK_FORMAT, version: H.PACK_VERSION, game: 'memphis-sigil-north-memphis', engine: 'ds/engine/northmemphis',
            exported: 'editor content pack; the DS engine still reads its own C tables (masters.h, town_data.h, econ.c) until an engine import step is added',
            data: C, validation: v
        };
    };
    H.unpackPack = obj => {
        let p = obj;
        if (typeof p === 'string') { try { p = JSON.parse(p); } catch (e) { return { ok: false, error: 'The pack is not valid JSON.' }; } }
        if (!p || typeof p !== 'object') return { ok: false, error: 'The pack is empty or not an object.' };
        if (p.format !== H.PACK_FORMAT) return { ok: false, error: 'This is not a North Memphis content pack.' };
        if (p.version !== H.PACK_VERSION) return { ok: false, error: 'Unsupported pack version ' + p.version + ' (expected ' + H.PACK_VERSION + ').' };
        if (!p.data || typeof p.data !== 'object') return { ok: false, error: 'The pack has no game content.' };
        const C = H.fix(p.data), v = H.validate(C);
        if (v.errors.length) return { ok: false, error: v.errors.join(' '), data: C, validation: v };
        return { ok: true, data: C, validation: v };
    };
    H.applyPack = (P, obj) => { const r = H.unpackPack(obj); if (!r.ok) return r; const C = H.set(P, r.data); return { ok: true, data: C, validation: H.validate(C) }; };

    /* ---------------- 3D map preview: seven districts shown as a walkable world3d level ---------------- */
    const hexRgb = h => [parseInt(String(h || '#5a4a8a').slice(1, 3), 16) || 90, parseInt(String(h || '#5a4a8a').slice(3, 5), 16) || 70, parseInt(String(h || '#5a4a8a').slice(5, 7), 16) || 120];
    H.previewLevel = content => {
        const C = H.fix(content), W = C.world, objs = [], cols = 4, half = 96, spacing = 46;
        const at = i => ({ x: (i % cols - (cols - 1) / 2) * spacing, z: (Math.floor(i / cols) - .5) * (spacing + 8) });
        const finId = C.ending.finalDistrict, startIx = Math.max(0, C.districts.findIndex(d => d.id === 'smokey'));
        if (!C.districts.length) return { half, spawn: { x: 0, z: 0 }, yaw: 180, objs: [], objectives: [], gates: [], boss: { name: 'RIVERSIDE WAREHOUSE', area: '', hp: 520 }, goal: 0, hp: W.health, sky: [hexRgb(W.skyTop), hexRgb(W.skyBottom)], ground: hexRgb(W.ground), etypes: [], weapons: [] };
        C.districts.forEach((d, i) => {
            const p = at(i), col = hexRgb(d.col), base = d.id === finId;
            objs.push({ t: 'building', x: p.x, z: p.z - 13, w: 20, d: 12, h: 8, col, skin: 'plain' });
            objs.push({ t: 'prop', id: 'sign', x: p.x, z: p.z - 5, name: d.name });
            objs.push({ t: 'prop', id: 'lamp', x: p.x - 8, z: p.z + 8 }, { t: 'prop', id: 'lamp', x: p.x + 8, z: p.z + 8 });
            objs.push({ t: 'star', x: p.x - 6, z: p.z + 2, name: d.landmark });
            if (base) objs.push({ t: 'boss', x: p.x + 2, z: p.z + 6 });
            else objs.push({ t: 'enemy', kind: i % 2 ? 1 : 0, x: p.x + 8, z: p.z + 9 });
            C.venues.filter(v => v.district === d.id).forEach((v, vi) => {
                objs.push({ t: 'building', x: p.x - 10 + vi * 10, z: p.z + 4, w: 8, d: 6, h: 5, col: v.kind === 'back room' ? [50, 130, 70] : [150, 50, 120], skin: 'plain', name: v.name });
                objs.push({ t: 'prop', id: 'crate', x: p.x - 10 + vi * 10, z: p.z + 8 });
            });
            C.masters.filter(m => m.district === d.id).forEach((m, mi) => {
                objs.push({ t: 'npc', x: p.x - 6 + mi * 7, z: p.z + 1, name: m.producer, role: 'stand', line: m.tape, look: i % 2 ? 'man_guard' : 'man_worker', sex: 'm', body: 'average', outfit: 'shirt' });
            });
            if (d.id === finId) objs.push({ t: 'prop', id: 'sign', x: p.x, z: p.z + 6, name: C.ending.venue });
        });
        const sp = at(startIx);
        const objectives = C.masters.map((m, i) => {
            const di = Math.max(0, C.districts.findIndex(d => d.id === m.district)), p = at(di);
            return { id: m.id + ':master', kind: 'master', name: m.tape, area: m.district, areaName: C.districts[di] ? C.districts[di].name : '', x: p.x - 6, z: p.z + 1, order: i + 1 };
        });
        const gates = C.districts.map((d, i) => { const p = at(i); return { area: d.id, name: d.name, links: d.links.slice(), x: p.x, z: p.z + 13 }; });
        const boss = { name: String(C.ending.venue || 'RIVERSIDE WAREHOUSE').toUpperCase().slice(0, 31), hp: 620, sh: 0, spd: 34, dmg: 14, cd: 50, burst: 2, acc: 40, score: 5000, scale: 180, range: 15, col: [220, 60, 90] };
        const etypes = [
            { name: 'crew', hp: 70, sh: 0, spd: 26, dmg: 6, cd: 60, burst: 1, acc: 30, score: 100, scale: 100, range: 12, col: [120, 140, 150] },
            { name: 'guard', hp: 110, sh: 0, spd: 28, dmg: 9, cd: 50, burst: 2, acc: 35, score: 180, scale: 110, range: 12, col: [140, 80, 150] },
            { name: 'warehouse', hp: 180, sh: 0, spd: 30, dmg: 11, cd: 45, burst: 2, acc: 38, score: 260, scale: 120, range: 13, col: [90, 90, 190] },
            boss
        ];
        const weapons = [{ name: 'PISTOL', dmg: 12, rate: 10, mag: 12, pellets: 1, reserve: 120, spread: 20, autof: 0, reload: 60 }];
        const sky = [hexRgb(W.skyTop), hexRgb(W.skyBottom)], ground = hexRgb(W.ground);
        return { half, spawn: { x: sp.x, z: sp.z + 16 }, yaw: 180, objs, objectives, gates, boss: { name: boss.name, area: finId, hp: boss.hp }, goal: objectives.length + 1, hp: W.health, sky, ground, etypes, weapons };
    };

    /* ---------------- legacy world3d campaign API (kept for existing tests and projects) ---------------- */
    H.campaign = content => {
        const C = H.fix(content), finArea = H.finalArea(C);
        const areas = C.areas.map(a => ({
            id: a.id, name: a.name, kind: a.kind, final: a === finArea, pay: a.pay,
            requires: { respect: a.open || 0, sigils: a.sigil ? [a.sigil] : [] },
            objectives: a.objective.name ? [{ id: a.id + ':' + (a.objective.kind || 'track'), kind: a.objective.kind || 'track', name: a.objective.name, area: a.id }] : [],
            rivals: C.rivals.filter(r => r.area === a.id).map(r => ({ id: r.id, name: r.name, reward: r.reward, sigil: r.sigil }))
        }));
        const objectives = areas.flatMap(a => a.objectives);
        const fin = H.finalArea({ areas });
        const finalRival = fin && fin.rivals[fin.rivals.length - 1] || null;
        return { areas, objectives, finalArea: fin ? fin.id : null, finalRival };
    };
    H.finalArea = C => { const areas = (C && C.areas) || []; return areas.find(a => a.final) || areas.slice().reverse().find(a => a.kind === 'battle') || areas[areas.length - 1] || null; };
    H.canEnter = (state, area) => (state.respect || 0) >= area.requires.respect && area.requires.sigils.every(s => (state.sigils || []).includes(s));
    H.simulate = content => {
        const camp = H.campaign(content), state = { respect: 0, cash: 0, sigils: [], objectives: [], beaten: [], won: false }, steps = [], done = new Set();
        let progress = true, guard = 0;
        while (progress && guard++ < 60) {
            progress = false;
            for (const a of camp.areas) {
                if (done.has(a.id) || !H.canEnter(state, a)) continue;
                if (a.kind === 'gig') { state.respect += 6; state.cash += a.pay || 90; steps.push({ area: a.id, what: 'gig', respect: 6, cash: a.pay || 90 }); }
                for (const r of a.rivals) {
                    state.respect += r.reward.respect || 0; state.cash += r.reward.cash || 0; state.beaten.push(r.id);
                    if (r.sigil && !state.sigils.includes(r.sigil)) state.sigils.push(r.sigil);
                    steps.push({ area: a.id, what: 'rival', rival: r.name, respect: r.reward.respect || 0, sigil: r.sigil || null });
                }
                for (const o of a.objectives) { state.objectives.push(o.id); steps.push({ area: a.id, what: o.kind, objective: o.name }); }
                if (a.final) {
                    state.won = !!camp.finalRival && state.beaten.includes(camp.finalRival.id) && state.objectives.length === camp.objectives.length;
                    steps.push({ area: a.id, what: 'final', rival: camp.finalRival ? camp.finalRival.name : '', won: state.won });
                }
                done.add(a.id); progress = true;
            }
        }
        const stuck = camp.areas.filter(a => !done.has(a.id)).map(a => ({ area: a.id, name: a.name, needs: a.requires, why: (state.sigils || []).filter(s => !a.requires.sigils.includes(s)) }));
        if (!state.won && camp.finalArea && done.has(camp.finalArea)) stuck.push({ area: camp.finalArea, name: 'Final battle', needs: { objectives: camp.objectives.length, rival: camp.finalRival ? camp.finalRival.name : null }, why: 'the final area was reached but not every objective or rival was beaten' });
        return { ok: state.won, steps, state, stuck, objectives: camp.objectives.length };
    };
    H.SPACING = 46;
    H.level = content => {
        const C = H.fix(content), objs = [], cols = 4, half = 96, W = C.world;
        if (!C.areas.length) return { half, spawn: { x: 0, z: 0 }, yaw: 180, objs: [] };
        const at = i => ({ x: (i % cols - (cols - 1) / 2) * H.SPACING, z: (Math.floor(i / cols) - .5) * (H.SPACING + 8) });
        const fin = H.finalArea(C), finalRival = fin && C.rivals.filter(r => r.area === fin.id).slice(-1)[0];
        C.areas.forEach((a, i) => {
            const p = at(i), col = hexRgb(a.col);
            objs.push({ t: 'building', x: p.x, z: p.z - 13, w: 20, d: 12, h: 8, col, skin: a.skin || 'plain', poster: a.poster || undefined, roof: a.roof || undefined });
            objs.push({ t: 'prop', id: 'lamp', x: p.x - 8, z: p.z + 8 }, { t: 'prop', id: 'sign', x: p.x + 8, z: p.z + 8 });
            if (a.kind === 'studio') objs.push({ t: 'prop', id: 'bench', x: p.x, z: p.z + 5 }, { t: 'prop', id: 'crate', x: p.x + 10, z: p.z + 4 });
            if (a.kind === 'gig') objs.push({ t: 'prop', id: 'bench', x: p.x - 5, z: p.z + 4 }, { t: 'prop', id: 'bench', x: p.x + 5, z: p.z + 4 }, { t: 'npc', x: p.x - 6, z: p.z + 1 }, { t: 'npc', x: p.x + 6, z: p.z + 1 });
            C.rivals.filter(r => r.area === a.id).forEach(r => objs.push({ t: 'npc', x: p.x + 5, z: p.z + 4, name: r.name, role: r.role || 'stand', line: r.style, look: r.look, sex: r.sex, body: r.body, outfit: r.outfit }));
            if (a.objective.name) objs.push({ t: 'star', x: p.x - 6, z: p.z + 2, name: a.objective.name });
            if (a.kind === 'quest' || a.kind === 'gig') objs.push({ t: 'health', x: p.x + 9, z: p.z + 10 });
            if (a.kind === 'battle') objs.push({ t: 'enemy', kind: 0, x: p.x - 9, z: p.z + 10 }, { t: 'enemy', kind: i % 2 ? 2 : 1, x: p.x + 10, z: p.z + 11 });
            if (a === fin) objs.push({ t: 'boss', x: p.x + 2, z: p.z + 6 });
            if (a.open > 0 || a.sigil) objs.push({ t: 'prop', id: 'lamp', x: p.x - 9, z: p.z + 13 }, { t: 'prop', id: 'lamp', x: p.x + 9, z: p.z + 13 });
        });
        const sp = at(Math.max(0, C.areas.findIndex(a => a.kind === 'studio')));
        const objectives = C.areas.filter(a => a.objective.name).map(a => {
            const p = at(C.areas.indexOf(a));
            return { id: a.id + ':' + (a.objective.kind || 'track'), kind: a.objective.kind || 'track', name: a.objective.name, area: a.id, areaName: a.name, x: p.x - 6, z: p.z + 2 };
        });
        const gates = C.areas.filter(a => a.open > 0 || a.sigil).map(a => { const p = at(C.areas.indexOf(a)); return { area: a.id, name: a.name, respect: a.open || 0, sigils: a.sigil ? [a.sigil] : [], x: p.x, z: p.z + 13 }; });
        const boss = { name: String(finalRival ? finalRival.name : 'THE WARDEN').toUpperCase().slice(0, 31), hp: 520, sh: 0, spd: 34, dmg: 14, cd: 50, burst: 2, acc: 40, score: 5000, scale: 170, range: 15, col: [220, 60, 90] };
        const etypes = [
            { name: 'static', hp: 60, sh: 0, spd: 26, dmg: 6, cd: 60, burst: 1, acc: 30, score: 100, scale: 100, range: 12, col: [120, 140, 150] },
            { name: 'northside', hp: 110, sh: 0, spd: 28, dmg: 9, cd: 50, burst: 2, acc: 35, score: 180, scale: 110, range: 12, col: [140, 80, 150] },
            { name: 'warden guard', hp: 180, sh: 0, spd: 30, dmg: 11, cd: 45, burst: 2, acc: 38, score: 260, scale: 120, range: 13, col: [90, 90, 190] },
            boss
        ];
        const weapons = [{ name: 'SIDEARM', dmg: 12, rate: 10, mag: 12, pellets: 1, reserve: 120, spread: 20, autof: 0, reload: 60 }];
        const sky = [hexRgb(W.skyTop), hexRgb(W.skyBottom)], ground = hexRgb(W.ground);
        return { half, spawn: { x: sp.x, z: sp.z + 16 }, yaw: 180, objs, objectives, gates, boss: { name: boss.name, area: fin ? fin.id : '', hp: boss.hp }, goal: objectives.length, hp: W.health, sky, ground, etypes, weapons };
    };

    if (node) module.exports = H; else root.NRNorthMemphis = H;
})(typeof self !== 'undefined' ? self : this);
