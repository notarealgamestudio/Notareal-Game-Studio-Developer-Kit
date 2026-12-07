/* NOTAREAL Richmond 64: the editor-facing half of the N64 getaway-driving shooter.
 * This file is the source of truth for the default game. tools/gen_richmond64_defaults.js turns DEFAULT into
 * ds/engine/richmond64/source/rich_default.h, and the engine reads the same 'RG64' / 'RGST' sections from the ROM's
 * NRGDATA1 block when a project is exported over it. Every number here is an editable option in the editor's
 * Richmond 64 tab: districts, streets, car, guns, crews, jobs, look and rules. */
(function (root) {
'use strict';
const C = {};
C.FORMAT = 'notareal-richmond64';
C.VERSION = 1;

C.MAX_DIST = 10;            /* districts in the map table */
C.MAX_WEAPONS = 6;
C.MAX_TYPES = 6;
C.MAX_JOBS = 10;
C.MAX_STREETS = 10;
C.DIST_BYTES = 32; C.WEAPON_BYTES = 24; C.TYPE_BYTES = 32; C.JOB_BYTES = 20; C.LOOK_BYTES = 48;
C.HEAD_BYTES = 40; C.STREET_BYTES = 16; C.RULE_BYTES = 8; C.POLICE_BYTES = 8;
C.MAX_CAST = 12; C.CAST_BYTES = 48; C.PLAYER_BYTES = 20; C.CAST_LINE = 26;   /* the people: 1 record each in the tail */
C.STATION_BYTES = 16; C.MAX_TRACKS = 6; C.TRACK_LINE = 40;                  /* the car radio in the story section */
C.LINE = 40;                /* story line record (39 characters + terminator) */
C.BRIEF = 68;               /* job briefing record */
C.MAX_PROLOGUE = 12; C.MAX_RADIO = 8; C.MAX_ENDING = 10;

const rgb = (r, g, b) => (r & 31) | ((g & 31) << 5) | ((b & 31) << 10);
C.rgb = rgb;
C.hex = v => '#' + [v & 31, (v >> 5) & 31, (v >> 10) & 31].map(c => Math.round(c * 255 / 31).toString(16).padStart(2, '0')).join('');
/* the editor's colour picker is 8 bits per channel and the engine is 5: scale, do not mask (masking turns 128 into 0) */
C.pack = hex => { const n = parseInt(String(hex).slice(1), 16), s = c => Math.round(c * 31 / 255); return rgb(s(n >> 16 & 255), s(n >> 8 & 255), s(n & 255)); };

/* district kind: 0 = city blocks, 1 = open grass, 2 = water, 3 = low blocks */
C.KINDS = ['City blocks', 'Open grass / park', 'Water (the river)', 'Low houses'];
/* run type: 0 = collect the crew and get them to the drop, 1 = shakedown (cops start on you, cool the heat to win) */
C.JOB_KINDS = ['Getaway (pickup, then drop)', 'Shakedown (lose the heat)'];
C.STREET_EW = ['MAIN ST', 'WATER ST', 'IRVINE ST', 'LANCASTER AVE', '2ND ST', '3RD ST', '4TH ST', 'KEENELAND DR', 'BOGGS LN', 'BARNES MILL RD'];
C.STREET_NS = ['1ST ST', '2ND ST', '3RD ST', 'ESTILL AVE', 'COLLINS ST', 'MAPLE AVE', 'CHESTNUT ST', 'UNIVERSITY DR', 'GIBSON BAY RD', 'TATES CREEK RD'];

C.DISTRICTS = [
    { name: 'EKU CAMPUS', kind: 3, x0: 10, y0: 2, x1: 58, y1: 26, hmin: 9, hmax: 17, wall: rgb(19, 8, 4), roof: rgb(11, 5, 3), trim: rgb(25, 22, 16) },
    { name: 'MILLER PARK', kind: 1, x0: 58, y0: 2, x1: 92, y1: 20, hmin: 0, hmax: 0, wall: rgb(8, 17, 6), roof: rgb(8, 17, 6), trim: rgb(14, 20, 10) },
    { name: 'KENTUCKY RIVER', kind: 2, x0: 0, y0: 0, x1: 8, y1: 100, hmin: 0, hmax: 0, wall: rgb(5, 11, 19), roof: rgb(5, 11, 19), trim: rgb(9, 16, 24) },
    { name: 'EAST INDUSTRIAL', kind: 3, x0: 72, y0: 55, x1: 100, y1: 100, hmin: 10, hmax: 20, wall: rgb(17, 16, 14), roof: rgb(10, 10, 10), trim: rgb(24, 20, 8) },
    { name: 'SOUTH END', kind: 3, x0: 8, y0: 66, x1: 74, y1: 100, hmin: 6, hmax: 11, wall: rgb(20, 17, 13), roof: rgb(9, 9, 11), trim: rgb(16, 20, 12) },
    { name: 'DOWNTOWN', kind: 0, x0: 0, y0: 0, x1: 100, y1: 100, hmin: 18, hmax: 46, wall: rgb(16, 13, 12), roof: rgb(9, 9, 10), trim: rgb(28, 24, 14) }
];

/* dmg 0.1 steps, rate = ticks between shots, spread in radians, range in metres */
C.WEAPONS = [
    { name: 'GLOCK 19', dmg: 2.0, rate: 14, mag: 15, reserve: 90, spread: 0.022, pellets: 1, range: 34, auto: 0, reload: 52 },
    { name: 'MP5 SMG', dmg: 1.3, rate: 5, mag: 30, reserve: 180, spread: 0.060, pellets: 1, range: 26, auto: 1, reload: 68 },
    { name: 'AR-15', dmg: 2.6, rate: 7, mag: 30, reserve: 150, spread: 0.028, pellets: 1, range: 52, auto: 1, reload: 76 },
    { name: 'MOSSBERG', dmg: 1.5, rate: 32, mag: 6, reserve: 42, spread: 0.170, pellets: 7, range: 16, auto: 0, reload: 92 }
];

/* gun = index into WEAPONS: the runner carries a pistol, the bruiser a shotgun, the sharpshot a rifle */
C.TYPES = [
    { name: 'RUNNER', hp: 5, speed: 4.6, range: 22, rate: 34, dmg: 4, pellets: 1, acc: 0.50, scale: 1.00, gun: 0, body: rgb(17, 12, 6), pants: rgb(8, 8, 12), skin: rgb(24, 18, 13), hair: rgb(3, 3, 4) },
    { name: 'BRUISER', hp: 12, speed: 3.2, range: 15, rate: 55, dmg: 9, pellets: 4, acc: 0.40, scale: 1.20, gun: 3, body: rgb(9, 9, 11), pants: rgb(6, 6, 8), skin: rgb(20, 15, 11), hair: rgb(5, 4, 3) },
    { name: 'SHARPSHOT', hp: 4, speed: 2.6, range: 46, rate: 110, dmg: 16, pellets: 1, acc: 0.80, scale: 1.00, gun: 2, body: rgb(6, 12, 8), pants: rgb(5, 9, 6), skin: rgb(22, 17, 13), hair: rgb(20, 14, 6) }
];

/* pickup corner (cell), drop corner (cell), enemies, seconds on the clock, type (0 getaway, 1 shakedown),
 * contact (who briefs the run: an index into CAST) */
C.JOBS = [
    { name: 'FIRST RUN', px: 45, pz: 45, dx: 30, dz: 75, enemies: 5, seconds: 210, type: 0, contact: 1, brief: "CREW'S AT MAIN AND 2ND. GET THEM TO THE SOUTH END." },
    { name: 'EAST RUN', px: 30, pz: 75, dx: 85, dz: 80, enemies: 7, seconds: 210, type: 0, contact: 2, brief: 'THEY MADE THE SOUTH END. RUN THEM TO BYBEE POTTERY.' },
    { name: 'CAMPUS', px: 85, pz: 80, dx: 25, dz: 20, enemies: 8, seconds: 240, type: 0, contact: 0, brief: 'DROP AT EKU. THEN PICK UP THE BRIEFCASE ON COLLINS.' },
    { name: 'RIVER RD', px: 25, pz: 20, dx: 45, dz: 55, enemies: 9, seconds: 240, type: 0, contact: 3, brief: 'BRIEFCASE IS HOT. GET IT OUT OF DOWNTOWN, WEST SIDE.' },
    { name: 'LAST RUN', px: 45, pz: 55, dx: 55, dz: 30, enemies: 12, seconds: 270, type: 0, contact: 4, brief: 'THE BUYERS ARE AT MAIN AND WATER. END THIS.' },
    { name: 'SHAKEDOWN', px: 55, pz: 30, dx: 55, dz: 30, enemies: 10, seconds: 210, type: 1, contact: 0, brief: 'THEY HAVE THE PLATE. LOSE THE COPS BEFORE THE BRIDGE.' }
];

C.CAR = { name: 'MUSTANG GT', vtop: 44, accel: 10.5, brake: 24, grip: 1.00, amax: 26, steer: 1.85, mass: 1.00, body: rgb(26, 6, 4), roof: rgb(9, 9, 10), trim: rgb(31, 27, 8) };

/* patrol cars: white body, navy stripe, red/blue light bar (the engine swaps the light's red and blue for the flash) */
C.POLICE = { body: rgb(29, 29, 31), stripe: rgb(3, 5, 18), light: rgb(28, 4, 4) };

/* You: the driver of this game. A name and four colours, because you are a person in this city, not a camera. */
C.YOU = { name: 'STEVE', body: rgb(8, 10, 22), pants: rgb(7, 7, 10), skin: rgb(24, 18, 13), hair: rgb(20, 14, 8) };
/* The city's people, taken from the studio's own games: the ICW roster, Bmac, the Moonlight Holler farm and the
 * store. role 0 walks the sidewalks (the crowd you can talk to, or run over); role 1 stays off the street and is
 * only a face on a briefing or in the car. One line each, and the line is what they say when a run briefs you. */
C.CAST = [
    { name: 'AUSTIN', role: 0, body: rgb(25, 5, 5), pants: rgb(5, 5, 7), skin: rgb(21, 16, 12), hair: rgb(2, 2, 2), line: 'NOT IN MY STORE. NOT EVER.' },
    { name: 'MICHELLE', role: 0, body: rgb(5, 10, 22), pants: rgb(4, 4, 5), skin: rgb(23, 17, 13), hair: rgb(7, 5, 4), line: 'CREW IS WAITING. MOVE IT.' },
    { name: 'JOE', role: 0, body: rgb(4, 4, 4), pants: rgb(5, 5, 7), skin: rgb(19, 15, 12), hair: rgb(25, 25, 25), line: 'THEY MOVED THE DROP AGAIN.' },
    { name: 'DEX', role: 0, body: rgb(15, 7, 20), pants: rgb(4, 4, 5), skin: rgb(2, 2, 2), hair: rgb(2, 2, 2), line: 'COPS FIRST. MONEY LATER.' },
    { name: 'BMAC', role: 1, body: rgb(6, 22, 8), pants: rgb(9, 11, 6), skin: rgb(25, 19, 14), hair: rgb(4, 3, 2), line: 'NO GUN? I MANAGE.' },
    { name: 'REBECCA', role: 0, body: rgb(15, 15, 15), pants: rgb(6, 9, 16), skin: rgb(23, 18, 14), hair: rgb(5, 4, 3), line: 'WATER THEM BEFORE YOU GO.' },
    { name: 'DANNY', role: 0, body: rgb(13, 13, 15), pants: rgb(4, 4, 5), skin: rgb(16, 11, 7), hair: rgb(12, 8, 5), line: 'I ONCE FOUGHT A MONSTER.' },
    { name: 'PYTHON', role: 0, body: rgb(5, 16, 8), pants: rgb(5, 16, 7), skin: rgb(5, 16, 8), hair: rgb(0, 0, 0), line: 'TOUCH THE CAR AND BLEED.' },
    { name: 'CLIFF', role: 0, body: rgb(5, 10, 22), pants: rgb(23, 21, 16), skin: rgb(15, 10, 7), hair: rgb(23, 21, 16), line: 'BLUE LIGHTS. TWO BLOCKS.' },
    { name: 'SQUID', role: 0, body: rgb(5, 16, 11), pants: rgb(4, 4, 5), skin: rgb(22, 18, 11), hair: rgb(4, 4, 5), line: 'JUST HERE FOR THE FOOD.' },
    { name: 'HEATHER', role: 0, body: rgb(5, 10, 22), pants: rgb(4, 4, 5), skin: rgb(24, 18, 14), hair: rgb(9, 17, 30), line: 'SMILE. THE CAMERA IS ON.' }
];

C.LOOK = {
    name: 'NEON DUSK', sky0: rgb(5, 7, 19), sky1: rgb(31, 15, 8), fog: rgb(24, 14, 9), road: rgb(9, 9, 11),
    walkA: rgb(16, 15, 14), walkB: rgb(14, 13, 12), grass: rgb(10, 16, 7), water: rgb(5, 11, 19), lane: rgb(31, 25, 6), fogk: 0.0135
};

/* Every rule is one number the engine multiplies by `mul` before showing it (so 0.1 shows as 0.1 and 1 as 1).
 * The engine keeps them in one table indexed by id, so the editor renders them generically. */
C.RULES = [
    { id: 1, key: 'car_hp', name: 'Car health', def: 260, min: 40, max: 1200, step: 10 },
    { id: 2, key: 'car_smoke', name: 'Smoke below (health)', def: 90, min: 0, max: 600, step: 5 },
    { id: 3, key: 'car_radius', name: 'Car half width (m)', def: 1.35, min: 0.6, max: 3, step: 0.05, mul: 100, int: true },
    { id: 4, key: 'car_len', name: 'Car length (m)', def: 4.6, min: 2, max: 9, step: 0.1, mul: 100, int: true },
    { id: 5, key: 'traffic_n', name: 'Traffic cars', def: 14, min: 0, max: 20, step: 1 },
    { id: 6, key: 'traffic_speed', name: 'Traffic speed (m/s)', def: 11, min: 0, max: 30, step: 0.5 },
    { id: 7, key: 'drift_grip', name: 'Handbrake grip', def: 1.7, min: 0.2, max: 8, step: 0.1, mul: 100, int: true },
    { id: 8, key: 'road_grip', name: 'Tyre grip on asphalt', def: 7.5, min: 1, max: 20, step: 0.1, mul: 100, int: true },
    { id: 9, key: 'offroad_grip', name: 'Tyre grip off road', def: 3.2, min: 0.5, max: 20, step: 0.1, mul: 100, int: true },
    { id: 10, key: 'road_amax', name: 'Lateral grip on asphalt', def: 1.00, min: 0.2, max: 3, step: 0.02, mul: 100, int: true },
    { id: 11, key: 'offroad_amax', name: 'Lateral grip off road', def: 0.62, min: 0.1, max: 3, step: 0.02, mul: 100, int: true },
    { id: 12, key: 'slide_bleed', name: 'Speed lost in a slide', def: 1.7, min: 0, max: 8, step: 0.1, mul: 100, int: true },
    { id: 13, key: 'wreck_impact', name: 'Wreck impact (m/s)', def: 7.5, min: 2, max: 40, step: 0.5, mul: 100, int: true },
    { id: 14, key: 'stall_time', name: 'Stall after a wreck (s)', def: 1.1, min: 0, max: 6, step: 0.1, mul: 100, int: true },
    { id: 15, key: 'nitro_mul', name: 'Throttle surge', def: 1.18, min: 1, max: 2, step: 0.02, mul: 100, int: true },
    { id: 16, key: 'p_speed', name: 'Walk speed (m/s)', def: 4.0, min: 1, max: 12, step: 0.2, mul: 100, int: true },
    { id: 17, key: 'p_sprint', name: 'Sprint speed (m/s)', def: 7.0, min: 1, max: 20, step: 0.2, mul: 100, int: true },
    { id: 18, key: 'p_hp', name: 'Your health', def: 100, min: 20, max: 500, step: 10 },
    { id: 19, key: 'p_shield', name: 'Vest points', def: 50, min: 0, max: 300, step: 10 },
    { id: 20, key: 'shield_delay', name: 'Vest refill delay (ticks)', def: 120, min: 0, max: 600, step: 10 },
    { id: 21, key: 'shield_rate', name: 'Vest refill rate', def: 0.30, min: 0, max: 2, step: 0.02, mul: 100, int: true },
    { id: 22, key: 'autoaim', name: 'Auto-aim cone (rad)', def: 0.20, min: 0, max: 1.2, step: 0.01, mul: 1000, int: true },
    { id: 23, key: 'enter_dist', name: 'Get-in reach (m)', def: 4.2, min: 1.5, max: 12, step: 0.1, mul: 100, int: true },
    { id: 24, key: 'cam_dist', name: 'Chase camera distance (m)', def: 7.5, min: 3, max: 20, step: 0.5, mul: 100, int: true },
    { id: 25, key: 'cam_h', name: 'Chase camera height (m)', def: 3.4, min: 1, max: 12, step: 0.2, mul: 100, int: true },
    { id: 26, key: 'job_bonus', name: 'Job bonus ($)', def: 500, min: 0, max: 5000, step: 50 },
    { id: 27, key: 'kill_score', name: 'Score per kill', def: 100, min: 0, max: 2000, step: 10 },
    { id: 28, key: 'rescue_time', name: 'Seconds stopped to drop', def: 2.0, min: 0.2, max: 10, step: 0.2, mul: 100, int: true },
    { id: 29, key: 'max_enemies', name: 'Crews at once', def: 14, min: 1, max: 20, step: 1 },
    { id: 30, key: 'marker_size', name: 'Objective marker size', def: 2.6, min: 0.5, max: 10, step: 0.2, mul: 100, int: true },
    { id: 31, key: 'traffic_hp', name: 'Traffic car health', def: 40, min: 1, max: 400, step: 10 },
    { id: 32, key: 'ammo_drop', name: 'Ammo per dropped mag', def: 18, min: 0, max: 120, step: 2 },
    /* police: heat is 0..100. Speeding and dropping crews raise it, breaking line of sight cools it, and a hot
     * enough city puts patrol cars on your bumper. */
    { id: 33, key: 'heat_speed', name: 'Police: speed that draws heat (m/s)', def: 20, min: 2, max: 60, step: 0.5, mul: 100, int: true },
    { id: 34, key: 'heat_rate', name: 'Police: heat per second speeding', def: 9, min: 0, max: 60, step: 1 },
    { id: 35, key: 'heat_kill', name: 'Police: heat per crew dropped', def: 25, min: 0, max: 100, step: 5 },
    { id: 36, key: 'heat_cool', name: 'Police: heat lost per second unseen', def: 5, min: 0, max: 60, step: 1 },
    { id: 37, key: 'cop_n', name: 'Police: patrol cars', def: 3, min: 0, max: 6, step: 1 },
    { id: 38, key: 'cop_speed', name: 'Police: top speed (m/s)', def: 40, min: 5, max: 90, step: 1, mul: 100, int: true },
    { id: 39, key: 'cop_accel', name: 'Police: acceleration (m/s²)', def: 12, min: 1, max: 40, step: 0.5, mul: 100, int: true },
    { id: 40, key: 'cop_hp', name: 'Police: car health', def: 90, min: 1, max: 500, step: 10 },
    { id: 41, key: 'cop_ram', name: 'Police: ram damage', def: 5, min: 0, max: 60, step: 1 },
    { id: 42, key: 'bust_time', name: 'Police: seconds stopped to be busted', def: 2.5, min: 0.2, max: 12, step: 0.5, mul: 100, int: true },
    { id: 43, key: 'bust_dist', name: 'Police: bust distance (m)', def: 7, min: 2, max: 20, step: 0.5, mul: 100, int: true },
    { id: 44, key: 'heat_start', name: 'Shakedown: starting heat', def: 55, min: 5, max: 100, step: 5 },
    /* the street: the crowd walking the sidewalks, and the wanted stars over the heat bar */
    { id: 45, key: 'ped_n', name: 'People on the street', def: 10, min: 0, max: 16, step: 1 },
    { id: 46, key: 'ped_speed', name: 'Crowd walk speed (m/s)', def: 1.5, min: 0.2, max: 6, step: 0.1, mul: 100, int: true },
    { id: 47, key: 'ped_heat', name: 'Police: heat per person hit', def: 20, min: 0, max: 100, step: 5 },
    { id: 48, key: 'star_heat', name: 'Heat per wanted star', def: 20, min: 4, max: 50, step: 1 },
    /* corners: the crowd turns onto the other side of the block, and stops at a kerb until the cross street is clear */
    { id: 49, key: 'ped_turn', name: 'Crowd corner turns (%)', def: 45, min: 0, max: 100, step: 5 },
    { id: 50, key: 'ped_gap', name: 'Crossing: gap in traffic (m)', def: 18, min: 3, max: 60, step: 1, mul: 100, int: true },
    { id: 51, key: 'ped_wait', name: 'Crossing: kerb patience (s)', def: 3.0, min: 0.2, max: 12, step: 0.2, mul: 100, int: true },
    { id: 52, key: 'traffic_yield', name: 'Traffic brakes for a pedestrian (m)', def: 16, min: 4, max: 60, step: 1, mul: 100, int: true },
    { id: 53, key: 'traffic_queue', name: 'Traffic queue gap (m)', def: 12, min: 4, max: 40, step: 1, mul: 100, int: true }
];

C.STORY = {
    prologue: [
        'RICHMOND, KENTUCKY. POPULATION 36,000.',
        'ONE CAR. FIVE RUNS. NO CLEAN EXITS.',
        '',
        'YOU DRIVE. THE CREW RIDES SHOTGUN AND',
        'DOES THE TALKING WITH THEIR GUNS.',
        '',
        'MAIN STREET TO THE BYBEE POTTERY WORKS,',
        'AND BACK BEFORE THE CLOCK RUNS OUT.'
    ],
    radio: [
        'CREW: NICE DRIVING. PICKUP\'S LIVE.',
        'CREW: THAT\'S THEM ON THE CORNER!',
        'CREW: I\'M HIT! KEEP MOVING!',
        'CREW: THE CAR\'S SMOKING, WATCH IT!',
        'CREW: DROP\'S CLEAR. GO GO GO!',
        'CREW: THEY BROUGHT HEAVIES. MOVE!',
        'CREW: COPS! KILL THE LIGHTS AND GO!',
        'CREW: HEAT\'S OFF. NICE DRIVING.'
    ],
    ending: [
        'THE BUYERS NEVER MADE MAIN STREET.',
        'THE BRIEFCASE WENT IN THE CUMBERLAND.',
        '',
        'RICHMOND WENT BACK TO BEING QUIET.',
        '',
        'THE CAR NEEDS A NEW PAINT JOB.',
        'THE END'
    ],
    /* the car radio: a station name and the tracks it plays. The HUD shows the station and a track while you drive */
    station: '94.7 BLUEGRASS',
    tracks: [
        'MULBERRY ROAD - CUMBERLAND TWO',
        'BARN BURNER - ICW ALL STARS',
        'BLUE LIGHTS - DEX',
        'TURNIP MONEY - REBECCA',
        'SAND AND SMOKE - BMAC',
        'CLOSING TIME ON MAIN - THE POTTERS'
    ]
};

C.DEFAULT = { title: 'RICHMOND 64', districts: C.DISTRICTS, weapons: C.WEAPONS, types: C.TYPES, jobs: C.JOBS, car: C.CAR, look: C.LOOK, police: C.POLICE,
    you: C.YOU, cast: C.CAST, streetEW: C.STREET_EW, streetNS: C.STREET_NS, rules: {}, story: C.STORY };
/* the rules as a plain { key: value } map so a project can override just one number */
C.ruleDefaults = () => { const o = {}; C.RULES.forEach(r => o[r.key] = r.def); return o; };

const wstr = (dst, off, s, n) => { const t = String(s == null ? '' : s).slice(0, n - 1); for (let i = 0; i < t.length; i++) dst[off + i] = t.charCodeAt(i) & 127; };
const rstr = (b, off, n) => String.fromCharCode.apply(null, b.subarray(off, off + n)).replace(/\0.*$/, '');
const clamp = (v, a, b) => Math.max(a, Math.min(b, v == null ? 0 : v));
const u16 = (v) => clamp(Math.round(v), 0, 65535);

C.encode = G => {
    G = G || C.DEFAULT;
    const D = (G.districts || C.DISTRICTS).slice(0, C.MAX_DIST), W = (G.weapons || C.WEAPONS).slice(0, C.MAX_WEAPONS);
    const T = (G.types || C.TYPES).slice(0, C.MAX_TYPES), J = (G.jobs || C.JOBS).slice(0, C.MAX_JOBS);
    const ew = (G.streetEW || C.STREET_EW).slice(0, C.MAX_STREETS), ns = (G.streetNS || C.STREET_NS).slice(0, C.MAX_STREETS);
    const cast = (G.cast || C.CAST).slice(0, C.MAX_CAST);
    if (!D.length) throw new Error('need at least one district');
    if (!W.length) throw new Error('need at least one gun');
    if (!T.length) throw new Error('need at least one crew type');
    if (!J.length) throw new Error('need at least one job');
    const rules = C.RULES.filter(r => (G.rules && G.rules[r.key] != null) || true);
    const ns_ = Math.min(ew.length, ns.length);
    const size = C.HEAD_BYTES + D.length * C.DIST_BYTES + W.length * C.WEAPON_BYTES + T.length * C.TYPE_BYTES + J.length * C.JOB_BYTES +
        C.LOOK_BYTES + ns_ * C.STREET_BYTES * 2 + rules.length * C.RULE_BYTES + C.POLICE_BYTES +
        C.PLAYER_BYTES + cast.length * C.CAST_BYTES;
    const out = new Uint8Array(size), dv = new DataView(out.buffer);
    out.set([82, 71, 54, 52], 0);            /* 'RG64' */
    out[4] = C.VERSION; out[5] = D.length; out[6] = W.length; out[7] = T.length; out[8] = J.length; out[9] = ns_;
    out[10] = rules.length; out[11] = cast.length;
    wstr(out, 12, G.title || 'RICHMOND 64', 24);
    let o = C.HEAD_BYTES;
    D.forEach(d => {
        wstr(out, o, d.name, 16); out[o + 16] = clamp(d.kind, 0, 3);
        out[o + 17] = clamp(d.x0, 0, 255); out[o + 18] = clamp(d.y0, 0, 255); out[o + 19] = clamp(d.x1, 0, 255); out[o + 20] = clamp(d.y1, 0, 255);
        out[o + 21] = clamp(d.hmin, 0, 60); out[o + 22] = clamp(d.hmax, 0, 60);
        dv.setUint16(o + 24, u16(d.wall), true); dv.setUint16(o + 26, u16(d.roof), true); dv.setUint16(o + 28, u16(d.trim), true);
        o += C.DIST_BYTES;
    });
    W.forEach(w => {
        wstr(out, o, w.name, 12); out[o + 12] = clamp(Math.round(w.dmg * 10), 1, 255); out[o + 13] = clamp(w.rate, 1, 255);
        out[o + 14] = clamp(w.mag, 1, 255); out[o + 15] = clamp(w.pellets, 1, 40); out[o + 16] = clamp(w.range, 2, 255);
        out[o + 17] = w.auto ? 1 : 0; out[o + 18] = clamp(w.reload, 1, 255);
        dv.setUint16(o + 20, u16(Math.round(w.spread * 1000)), true); dv.setUint16(o + 22, u16(w.reserve), true);
        o += C.WEAPON_BYTES;
    });
    T.forEach(t => {
        wstr(out, o, t.name, 10); dv.setUint16(o + 10, u16(t.hp), true); out[o + 12] = clamp(Math.round(t.speed * 10), 1, 255);
        out[o + 13] = clamp(t.range, 2, 255); out[o + 14] = clamp(t.rate, 1, 255); out[o + 15] = clamp(t.dmg, 1, 255);
        out[o + 16] = clamp(t.pellets, 1, 40); out[o + 17] = clamp(Math.round(t.acc * 100), 0, 100); out[o + 18] = clamp(Math.round(t.scale * 100), 30, 200);
        out[o + 19] = clamp(t.gun == null ? 0 : t.gun, 0, 255);
        dv.setUint16(o + 20, u16(t.body), true); dv.setUint16(o + 22, u16(t.pants), true);
        dv.setUint16(o + 24, u16(t.skin), true); dv.setUint16(o + 26, u16(t.hair), true);
        o += C.TYPE_BYTES;
    });
    J.forEach(j => {
        wstr(out, o, j.name, 10); out[o + 10] = clamp(j.px, 0, 255); out[o + 11] = clamp(j.pz, 0, 255);
        out[o + 12] = clamp(j.dx, 0, 255); out[o + 13] = clamp(j.dz, 0, 255); out[o + 14] = clamp(j.enemies, 1, 40);
        dv.setUint16(o + 16, u16(j.seconds), true); out[o + 18] = clamp(j.type | 0, 0, 1);
        out[o + 19] = clamp(j.contact == null ? 0 : j.contact, 0, C.MAX_CAST - 1);   /* who briefs this run */
        o += C.JOB_BYTES;
    });
    {
        const L = G.look || C.LOOK, car = G.car || C.CAR;
        const cols = [L.sky0, L.sky1, L.fog, L.road, L.walkA, L.walkB, L.grass, L.water, L.lane];
        cols.forEach((c, k) => dv.setUint16(o + k * 2, u16(c), true));
        dv.setUint16(o + 18, u16(Math.round((L.fogk == null ? 0.0135 : L.fogk) * 10000)), true);
        wstr(out, o + 20, car.name, 12);
        dv.setUint16(o + 32, u16(Math.round(car.vtop * 10)), true);
        out[o + 34] = clamp(Math.round(car.accel * 10), 1, 255); out[o + 35] = clamp(Math.round(car.brake * 10), 1, 255);
        out[o + 36] = clamp(Math.round(car.grip * 100), 1, 255); out[o + 37] = clamp(Math.round(car.amax * 10), 1, 255);
        out[o + 38] = clamp(Math.round(car.steer * 100), 1, 255); out[o + 39] = clamp(Math.round(car.mass * 100), 10, 255);
        dv.setUint16(o + 40, u16(car.body), true); dv.setUint16(o + 42, u16(car.roof), true); dv.setUint16(o + 44, u16(car.trim), true);
        o += C.LOOK_BYTES;
    }
    for (let i = 0; i < ns_; i++) { wstr(out, o, ew[i], C.STREET_BYTES); o += C.STREET_BYTES; }
    for (let i = 0; i < ns_; i++) { wstr(out, o, ns[i], C.STREET_BYTES); o += C.STREET_BYTES; }
    rules.forEach(r => {
        const v = G.rules && G.rules[r.key] != null ? +G.rules[r.key] : r.def;
        out[o] = r.id & 255; out[o + 1] = 0; dv.setUint16(o + 2, 0, true);
        dv.setFloat32(o + 4, v, true);
        o += C.RULE_BYTES;
    });
    {
        const pol = G.police || C.POLICE;
        dv.setUint16(o, u16(pol.body), true); dv.setUint16(o + 2, u16(pol.stripe), true); dv.setUint16(o + 4, u16(pol.light), true);
        o += C.POLICE_BYTES;
    }
    {
        /* you, then the people: name, four colours, role and one line */
        const you = G.you || C.YOU;
        wstr(out, o, you.name, 12);
        dv.setUint16(o + 12, u16(you.body), true); dv.setUint16(o + 14, u16(you.pants), true);
        dv.setUint16(o + 16, u16(you.skin), true); dv.setUint16(o + 18, u16(you.hair), true);
        o += C.PLAYER_BYTES;
        cast.forEach(c => {
            wstr(out, o, c.name, 12);
            dv.setUint16(o + 12, u16(c.body), true); dv.setUint16(o + 14, u16(c.pants), true);
            dv.setUint16(o + 16, u16(c.skin), true); dv.setUint16(o + 18, u16(c.hair), true);
            out[o + 20] = clamp(c.role | 0, 0, 1); out[o + 21] = 0;
            wstr(out, o + 22, c.line, C.CAST_LINE + 1);   /* the record holds 26 characters and wstr keeps a nul */
            o += C.CAST_BYTES;
        });
    }
    return out.subarray(0, o);
};

/* story text: prologue lines, radio barks, ending lines and one briefing per job */
C.encodeStory = G => {
    G = G || C.DEFAULT;
    const S = G.story || C.STORY, pro = (S.prologue || []).slice(-C.MAX_PROLOGUE), rad = (S.radio || []).slice(-C.MAX_RADIO), end = (S.ending || []).slice(-C.MAX_ENDING);
    const jobs = (G.jobs || C.JOBS).slice(0, C.MAX_JOBS);
    const trk = (S.tracks || []).slice(0, C.MAX_TRACKS);
    const size = 4 + C.MAX_PROLOGUE * C.LINE + C.MAX_RADIO * C.LINE + C.MAX_ENDING * C.LINE + C.MAX_JOBS * C.BRIEF +
        18 + C.MAX_TRACKS * C.TRACK_LINE;
    const out = new Uint8Array(size);
    out[0] = pro.length; out[1] = rad.length; out[2] = end.length; out[3] = jobs.length;
    let o = 4;
    const put = (arr, n, count) => { for (let i = 0; i < n; i++) { wstr(out, o, arr[i] || '', C.LINE); o += C.LINE; } };
    put(pro, pro.length); put(rad, rad.length); put(end, end.length);
    for (let i = 0; i < C.MAX_JOBS; i++) { wstr(out, o, (jobs[i] && jobs[i].brief) || '', C.BRIEF); o += C.BRIEF; }
    /* the car radio: station name, how many tracks, then the tracks (fixed 40-byte lines) */
    wstr(out, o, S.station || C.STORY.station, C.STATION_BYTES); o += C.STATION_BYTES;
    out[o] = trk.length; out[o + 1] = 0; o += 2;
    for (let i = 0; i < C.MAX_TRACKS; i++) { wstr(out, o, trk[i] || '', C.TRACK_LINE); o += C.TRACK_LINE; }
    return out.subarray(0, o);
};

C.parse = b => {
    b = b instanceof Uint8Array ? b : new Uint8Array(b);
    const dv = new DataView(b.buffer, b.byteOffset, b.byteLength);
    if (rstr(b, 0, 4) !== 'RG64') throw new Error('not an RG64 payload');
    const G = { version: b[4], title: rstr(b, 12, 24), districts: [], weapons: [], types: [], jobs: [], car: {}, look: {}, streetEW: [], streetNS: [], rules: {} };
    let o = C.HEAD_BYTES;
    for (let i = 0; i < b[5]; i++) {
        G.districts.push({ name: rstr(b, o, 16), kind: b[o + 16], x0: b[o + 17], y0: b[o + 18], x1: b[o + 19], y1: b[o + 20],
            hmin: b[o + 21], hmax: b[o + 22], wall: dv.getUint16(o + 24, true), roof: dv.getUint16(o + 26, true), trim: dv.getUint16(o + 28, true) });
        o += C.DIST_BYTES;
    }
    for (let i = 0; i < b[6]; i++) {
        G.weapons.push({ name: rstr(b, o, 12), dmg: b[o + 12] / 10, rate: b[o + 13], mag: b[o + 14], pellets: b[o + 15], range: b[o + 16],
            auto: b[o + 17], reload: b[o + 18], spread: dv.getUint16(o + 20, true) / 1000, reserve: dv.getUint16(o + 22, true) });
        o += C.WEAPON_BYTES;
    }
    for (let i = 0; i < b[7]; i++) {
        G.types.push({ name: rstr(b, o, 10), hp: dv.getUint16(o + 10, true), speed: b[o + 12] / 10, range: b[o + 13], rate: b[o + 14],
            dmg: b[o + 15], pellets: b[o + 16], acc: b[o + 17] / 100, scale: b[o + 18] / 100, gun: b[o + 19],
            body: dv.getUint16(o + 20, true), pants: dv.getUint16(o + 22, true), skin: dv.getUint16(o + 24, true), hair: dv.getUint16(o + 26, true) });
        o += C.TYPE_BYTES;
    }
    for (let i = 0; i < b[8]; i++) {
        G.jobs.push({ name: rstr(b, o, 10), px: b[o + 10], pz: b[o + 11], dx: b[o + 12], dz: b[o + 13], enemies: b[o + 14], seconds: dv.getUint16(o + 16, true), type: b[o + 18], contact: b[o + 19] });
        o += C.JOB_BYTES;
    }
    {
        const c = k => dv.getUint16(o + k * 2, true);
        G.look = { sky0: c(0), sky1: c(1), fog: c(2), road: c(3), walkA: c(4), walkB: c(5), grass: c(6), water: c(7), lane: c(8), fogk: dv.getUint16(o + 18, true) / 10000 };
        G.car = { name: rstr(b, o + 20, 12), vtop: dv.getUint16(o + 32, true) / 10, accel: b[o + 34] / 10, brake: b[o + 35] / 10,
            grip: b[o + 36] / 100, amax: b[o + 37] / 10, steer: b[o + 38] / 100, mass: b[o + 39] / 100,
            body: dv.getUint16(o + 40, true), roof: dv.getUint16(o + 42, true), trim: dv.getUint16(o + 44, true) };
        o += C.LOOK_BYTES;
    }
    const ns = b[9];
    for (let i = 0; i < ns; i++) { G.streetEW.push(rstr(b, o, C.STREET_BYTES)); o += C.STREET_BYTES; }
    for (let i = 0; i < ns; i++) { G.streetNS.push(rstr(b, o, C.STREET_BYTES)); o += C.STREET_BYTES; }
    for (let i = 0; i < b[10]; i++) {
        const id = b[o], key = (C.RULES.find(r => r.id === id) || {}).key;
        if (key) G.rules[key] = dv.getFloat32(o + 4, true);
        o += C.RULE_BYTES;
    }
    /* the patrol-car colours sit after the rules; an older block without them keeps the default paint */
    if (o + C.POLICE_BYTES <= b.length) {
        G.police = { body: dv.getUint16(o, true), stripe: dv.getUint16(o + 2, true), light: dv.getUint16(o + 4, true) };
    } else G.police = Object.assign({}, C.POLICE);
    o += C.POLICE_BYTES;
    /* you and the people sit after the patrol paint; a block that ends before them keeps the default cast */
    G.you = Object.assign({}, C.YOU); G.cast = [];
    if (o + C.PLAYER_BYTES <= b.length) {
        G.you = { name: rstr(b, o, 12), body: dv.getUint16(o + 12, true), pants: dv.getUint16(o + 14, true),
            skin: dv.getUint16(o + 16, true), hair: dv.getUint16(o + 18, true) };
        o += C.PLAYER_BYTES;
        for (let i = 0; i < b[11] && o + C.CAST_BYTES <= b.length; i++) {
            G.cast.push({ name: rstr(b, o, 12), body: dv.getUint16(o + 12, true), pants: dv.getUint16(o + 14, true),
                skin: dv.getUint16(o + 16, true), hair: dv.getUint16(o + 18, true), role: b[o + 20], line: rstr(b, o + 22, C.CAST_LINE) });
            o += C.CAST_BYTES;
        }
    }
    return G;
};

C.parseStory = b => {
    b = b instanceof Uint8Array ? b : new Uint8Array(b);
    const out = { prologue: [], radio: [], ending: [], briefs: [] };
    let o = 4;
    for (let i = 0; i < b[0]; i++) { out.prologue.push(rstr(b, o, C.LINE)); o += C.LINE; }
    for (let i = 0; i < b[1]; i++) { out.radio.push(rstr(b, o, C.LINE)); o += C.LINE; }
    for (let i = 0; i < b[2]; i++) { out.ending.push(rstr(b, o, C.LINE)); o += C.LINE; }
    for (let i = 0; i < C.MAX_JOBS; i++) { out.briefs.push(rstr(b, o, C.BRIEF)); o += C.BRIEF; }
    out.station = C.STORY.station; out.tracks = [];
    if (o + 18 <= b.length) {
        out.station = rstr(b, o, C.STATION_BYTES); o += C.STATION_BYTES;
        const n = Math.min(b[o], C.MAX_TRACKS); o += 2;
        for (let i = 0; i < n && o + C.TRACK_LINE <= b.length; i++) { out.tracks.push(rstr(b, o, C.TRACK_LINE)); o += C.TRACK_LINE; }
    }
    return out;
};

/* NRGDATA1 block: RG64 + RGST sections. Same wrapper every N64 engine in the kit uses (kit/nrkit.js patchROM). */
C.wrap = secs => {
    const hdr = 20 + 12 * secs.length; let off = (hdr + 15) & ~15;
    const offs = secs.map(([, d]) => { const o = off; off = (off + d.length + 15) & ~15; return o; });
    const total = off, block = new Uint8Array(total), dv = new DataView(block.buffer);
    block.set([78, 82, 71, 68, 65, 84, 65, 49], 0);      /* NRGDATA1 */
    dv.setUint32(8, 65536, true);                        /* capacity: the engine's 64 KB slot */
    dv.setUint32(12, total, true); dv.setUint32(16, secs.length, true);
    secs.forEach(([id, d], k) => {
        block.set(String(id).split('').map(ch => ch.charCodeAt(0)), 20 + k * 12);
        dv.setUint32(20 + k * 12 + 4, offs[k], true); dv.setUint32(20 + k * 12 + 8, d.length, true);
        block.set(d, offs[k]);
    });
    return block;
};

C.build = P => {
    const G = (P && P.race && P.race.richmond64) || (P && P.districts && P.weapons ? P : null) || C.DEFAULT;
    const pay = C.encode(G), story = C.encodeStory(G);
    return { block: C.wrap([['RG64', pay], ['RGST', story]]), bytes: pay.length + story.length,
        districts: (G.districts || C.DISTRICTS).length, jobs: (G.jobs || C.JOBS).length };
};

if (typeof module !== 'undefined') module.exports = C; else root.NRRichmond64 = C;
})(typeof window !== 'undefined' ? window : globalThis);
