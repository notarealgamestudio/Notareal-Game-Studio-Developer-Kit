/* NOTAREAL Cruise 64: the editor-facing half of the N64 cross-country arcade racer (Cruis'n / Gran Turismo inspired).
 * Source of truth for the default game: ds/tools/gen_cruise64_defaults.js turns DEFAULT into ds/engine/cruise64/source/crz_default.h,
 * and the engine reads the same layout from the ROM's 'CR64' (cars, stages) and 'CRST' (story text) sections when a game is patched in.
 * Every number below is an editable option: cars, stages, track pieces, weather, traffic, rivals, story. */
(function (root) {
'use strict';
const C = {};
C.FORMAT = 'notareal-cruise64';
C.VERSION = 1;
C.MAX_CARS = 12; C.MAX_STAGES = 12; C.MAX_PIECES = 64; C.PIECE_BYTES = 5; C.STAGE_HEAD = 96; C.CAR_BYTES = 32; C.HEAD_BYTES = 32;
C.STORY_INTRO = 200; C.STORY_OUTRO = 120;

C.STYLES = ['Muscle', 'Coupe', 'Supercar', 'Off-road', 'Hypercar', 'Wagon'];
C.THEMES = ['Pacific Coast', 'Desert', 'Mountain Pass', 'Heartland', 'Big City', 'Alps', 'Neon City', 'Sahara'];
C.TOD = ['Day', 'Sunset', 'Night', 'Dawn'];
C.WEATHER = ['Clear', 'Rain', 'Snow', 'Fog', 'Storm'];
C.FLAGS = { RAMP: 1, GAP: 2, TUNNEL: 4, BRIDGE: 8, WALLS: 16, CHECK: 32, NARROW: 64 };
C.SCENERY = ['None', 'Sparse', 'Dense', 'Buildings', 'Cliff / rock', 'Water / void', 'Billboards', 'Lamps + towers'];
/* named flags and scenery for the editor (boxes and left/right pickers); the engine reads only the packed byte */
C.FLAG_LIST = [['Ramp', C.FLAGS.RAMP], ['Gap jump', C.FLAGS.GAP], ['Tunnel', C.FLAGS.TUNNEL], ['Bridge', C.FLAGS.BRIDGE], ['Walls', C.FLAGS.WALLS], ['Checkpoint', C.FLAGS.CHECK], ['Narrow', C.FLAGS.NARROW]];
C.pieceFlags = p => C.FLAG_LIST.filter(([, b]) => ((p[3] | 0) & b)).map(([n]) => n);
C.pieceScenery = p => ({ left: C.SCENERY[(p[4] | 0) & 15] || 'None', right: C.SCENERY[((p[4] | 0) >> 4) & 15] || 'None' });
C.pieceText = p => {
    const sc = C.pieceScenery(p), fl = C.pieceFlags(p), curve = p[1] ? (p[1] > 0 ? p[1] + ' right' : (-p[1]) + ' left') : 'straight', hill = p[2] ? (p[2] > 0 ? p[2] + ' up' : (-p[2]) + ' down') : 'level';
    return p[0] + ' units, ' + curve + ', ' + hill + (fl.length ? ' · ' + fl.join(', ') : '') + ' · scenery ' + sc.left + ' / ' + sc.right;
};
const rgb = (r, g, b) => (r & 31) | ((g & 31) << 5) | ((b & 31) << 10);
C.rgb = rgb;

/* top = mph / 2, accel/grip/weight/nitro 0..100. unlock: 0 always, 1 clear story, 2 win every stage. */
C.CARS = [
    { name: 'Stallion 69', style: 0, top: 96, accel: 70, grip: 52, weight: 80, nitro: 60, unlock: 0, colors: [rgb(26, 3, 3), rgb(3, 8, 24), rgb(28, 24, 2), rgb(26, 26, 26)] },
    { name: 'Falcon GT', style: 1, top: 100, accel: 66, grip: 70, weight: 55, nitro: 62, unlock: 0, colors: [rgb(3, 16, 28), rgb(28, 28, 28), rgb(26, 5, 3), rgb(4, 4, 6)] },
    { name: 'Vortex RS', style: 2, top: 108, accel: 74, grip: 76, weight: 50, nitro: 70, unlock: 0, colors: [rgb(28, 3, 3), rgb(28, 24, 3), rgb(5, 24, 8), rgb(8, 8, 10)] },
    { name: 'Tempest 4x4', style: 3, top: 88, accel: 60, grip: 82, weight: 85, nitro: 55, unlock: 0, colors: [rgb(2, 14, 4), rgb(26, 14, 2), rgb(26, 26, 26), rgb(4, 6, 20)] },
    { name: 'Aurora S', style: 2, top: 112, accel: 78, grip: 72, weight: 48, nitro: 72, unlock: 0, colors: [rgb(26, 26, 3), rgb(28, 8, 18), rgb(3, 22, 26), rgb(28, 28, 28)] },
    { name: 'Rocket Lancer', style: 1, top: 104, accel: 82, grip: 64, weight: 52, nitro: 78, unlock: 0, colors: [rgb(8, 12, 28), rgb(28, 4, 4), rgb(28, 28, 28), rgb(12, 12, 14)] },
    { name: 'Pioneer Wagon', style: 5, top: 84, accel: 58, grip: 66, weight: 72, nitro: 50, unlock: 0, colors: [rgb(20, 14, 6), rgb(4, 14, 10), rgb(26, 26, 22), rgb(10, 10, 14)] },
    { name: 'Phantom X', style: 4, top: 118, accel: 84, grip: 78, weight: 44, nitro: 80, unlock: 0, colors: [rgb(6, 6, 8), rgb(26, 26, 28), rgb(20, 3, 3), rgb(3, 12, 24)] },
    { name: 'Black Comet', style: 4, top: 124, accel: 90, grip: 84, weight: 42, nitro: 90, unlock: 1, colors: [rgb(2, 2, 3), rgb(12, 2, 20), rgb(2, 14, 14), rgb(28, 20, 2)] },
    { name: 'Solar Flare', style: 2, top: 128, accel: 94, grip: 88, weight: 40, nitro: 96, unlock: 2, colors: [rgb(31, 22, 2), rgb(31, 6, 2), rgb(31, 31, 28), rgb(2, 20, 31)] }
];

/* piece = [len (8 m units), curve (-127..127, + = right), hill (-127..127, + = up), flags, scenery (left | right << 4)] */
const R = C.FLAGS.RAMP, G = C.FLAGS.GAP, T = C.FLAGS.TUNNEL, B = C.FLAGS.BRIDGE, W = C.FLAGS.WALLS, K = C.FLAGS.CHECK, N = C.FLAGS.NARROW;
const sc = (l, r) => l | (r << 4);

C.STAGES = [
    { name: 'Pacific Coast Highway', tag: 'Sunset on the cliffs', theme: 0, tod: 1, weather: 0, traffic: 4, rival: 2, rivalSpeed: 62, time0: 62, timeCheck: 34, width: 11, seed: 11,
      intro: 'Coast to Coast: ten thousand miles, eight roads, one winner. Dante Reyes is the favourite. Start in LA and do not get run off the cliff.',
      outro: 'Top three. The crowd in Santa Barbara knows your name. Dante is already gone. Next stop, the desert.',
      pieces: [[30,0,0,0,sc(4,5)],[16,20,4,0,sc(4,5)],[14,-24,8,0,sc(4,5)],[24,0,-6,K,sc(1,5)],[12,34,0,0,sc(4,5)],[10,-40,-8,0,sc(4,5)],[26,0,10,0,sc(2,5)],[8,0,0,R,sc(2,5)],[6,0,0,G,sc(0,5)],[24,0,-4,K,sc(1,5)],[14,-30,6,0,sc(4,5)],[14,28,0,0,sc(4,5)],[20,0,-8,0,sc(2,5)],[16,48,0,0,sc(4,5)],[30,0,8,B|W,sc(0,5)],[22,0,0,K,sc(6,5)],[14,-36,-6,0,sc(4,5)],[12,40,6,0,sc(4,5)],[28,0,0,0,sc(2,5)],[10,0,0,R,sc(1,5)],[6,0,0,G,sc(0,5)],[30,0,-6,K,sc(1,5)],[16,-22,4,0,sc(2,5)],[40,0,0,0,sc(6,5)]] },
    { name: 'Mojave Run', tag: 'Neon on the horizon', theme: 1, tod: 0, weather: 0, traffic: 5, rival: 5, rivalSpeed: 66, time0: 60, timeCheck: 32, width: 12, seed: 23,
      intro: 'Nevada. Flat, hot and wide open. Dante took the shortcut yesterday and left a trail of burned rubber. The strip lights glow ahead.',
      outro: 'You beat the heat. Calloway watches from his tower and raises the stakes: the prize is now a car nobody has seen.',
      pieces: [[34,0,0,0,sc(1,1)],[20,14,0,0,sc(1,1)],[16,-16,0,0,sc(4,1)],[30,0,6,K,sc(1,2)],[10,0,0,R,sc(1,1)],[7,0,0,G,sc(0,0)],[30,0,-4,0,sc(1,1)],[18,26,0,0,sc(4,4)],[18,-26,0,0,sc(4,4)],[30,0,0,K,sc(6,6)],[26,0,8,0,sc(1,1)],[16,40,-8,0,sc(4,1)],[20,0,0,0,sc(2,2)],[10,0,0,R,sc(1,1)],[8,0,0,G,sc(0,0)],[28,0,0,K,sc(1,1)],[14,-32,0,0,sc(4,1)],[14,34,0,0,sc(1,4)],[34,0,-6,0,sc(6,6)],[22,12,0,0,sc(1,1)],[24,0,0,K,sc(3,3)],[16,-20,4,0,sc(3,3)],[44,0,0,0,sc(7,7)]] },
    { name: 'Rocky Mountain Pass', tag: 'Snow, switchbacks and a tunnel', theme: 2, tod: 3, weather: 2, traffic: 3, rival: 3, rivalSpeed: 68, time0: 66, timeCheck: 36, width: 10, seed: 37,
      intro: 'Colorado at dawn. Snow on the pass and a tunnel through the mountain. The Tempest was built for this. Everyone else is going to slide.',
      outro: 'You came over the top ahead of the pack. Kasumi Ito, the Tokyo champion, has flown in to race you. She wants a word.',
      pieces: [[24,0,10,0,sc(2,4)],[14,32,10,0,sc(2,4)],[12,-44,8,0,sc(4,5)],[18,0,12,K,sc(2,4)],[12,56,6,0,sc(4,5)],[10,-60,0,0,sc(4,5)],[20,0,-6,0,sc(2,2)],[26,0,0,T|W,sc(4,4)],[20,0,-8,K,sc(2,4)],[14,36,-10,0,sc(2,4)],[14,-36,-6,0,sc(4,5)],[10,0,0,R,sc(2,2)],[7,0,0,G,sc(0,5)],[24,0,-8,0,sc(2,2)],[16,-52,0,K,sc(4,5)],[16,48,6,0,sc(4,5)],[22,0,10,0,sc(2,4)],[12,30,0,0,sc(2,2)],[16,-30,-6,K,sc(2,2)],[30,0,-8,0,sc(2,6)],[14,20,0,0,sc(2,2)],[40,0,0,0,sc(2,2)]] },
    { name: 'Heartland Storm', tag: 'Flat fields and wide skies', theme: 3, tod: 0, weather: 4, traffic: 7, rival: 1, rivalSpeed: 70, time0: 60, timeCheck: 31, width: 12, seed: 41,
      intro: 'Kansas. Cornfields to the horizon and a storm rolling in. Traffic is heavy. Rain on the road means you slide when you brake.',
      outro: 'Soaked and still winning. Dante missed a turn in the rain. Calloway sends a message: New York, tonight, no mistakes.',
      pieces: [[36,0,0,0,sc(2,2)],[22,12,0,0,sc(2,2)],[18,-14,2,0,sc(1,6)],[32,0,0,K,sc(2,2)],[20,22,0,0,sc(2,2)],[12,0,0,R,sc(1,1)],[8,0,0,G,sc(0,0)],[32,0,-2,0,sc(6,2)],[16,-30,0,0,sc(2,1)],[16,34,4,0,sc(2,1)],[30,0,0,K,sc(2,2)],[24,0,6,0,sc(2,2)],[18,-18,-6,0,sc(1,1)],[34,0,0,0,sc(6,6)],[14,38,0,0,sc(2,2)],[12,0,0,R,sc(1,1)],[8,0,0,G,sc(0,0)],[28,0,0,K,sc(2,2)],[16,-26,0,0,sc(2,2)],[20,26,0,0,sc(1,2)],[34,0,0,0,sc(2,2)],[44,0,0,0,sc(6,6)]] },
    { name: 'Manhattan Rush', tag: 'The city never lifts', theme: 4, tod: 2, weather: 0, traffic: 9, rival: 0, rivalSpeed: 74, time0: 62, timeCheck: 30, width: 12, seed: 53,
      intro: 'New York after dark. Towers, taxis and a bridge to cross. One wrong lane and you wreck. Dante is in the lead.',
      outro: 'You beat Dante on his home streets. He shakes your hand and tells you Calloway is cheating: the Black Comet has no brakes.',
      pieces: [[28,0,0,W,sc(3,3)],[18,0,0,W,sc(7,7)],[12,28,0,W,sc(3,3)],[14,-30,0,K|W,sc(3,3)],[26,0,0,W,sc(7,3)],[10,0,0,R,sc(6,6)],[7,0,0,G,sc(5,5)],[22,0,4,W,sc(3,3)],[14,38,0,W,sc(3,3)],[14,-38,0,W,sc(3,3)],[30,0,0,B|W,sc(5,5)],[24,0,0,K|W,sc(7,7)],[16,-40,0,W,sc(3,3)],[16,40,0,W,sc(3,3)],[22,0,-4,W,sc(7,3)],[10,0,0,R,sc(6,6)],[7,0,0,G,sc(5,5)],[26,0,0,K|W,sc(3,3)],[14,30,0,W,sc(3,7)],[20,0,0,W,sc(3,3)],[16,-30,0,W,sc(3,3)],[40,0,0,W,sc(7,7)]] },
    { name: 'Alpine Express', tag: 'Chalets, lakes and hairpins', theme: 5, tod: 0, weather: 0, traffic: 4, rival: 6, rivalSpeed: 76, time0: 62, timeCheck: 32, width: 10, seed: 67,
      intro: 'Switzerland. The race goes international. Narrow roads, hairpins and a lake far below. The scenery will not save you from the cliff.',
      outro: 'Gold on the Alps. Kasumi is two seconds behind and smiling. She says Tokyo will be different.',
      pieces: [[24,0,6,0,sc(2,5)],[14,40,8,0,sc(2,4)],[12,-50,6,0,sc(4,5)],[20,0,8,K,sc(2,5)],[12,64,4,0,sc(4,5)],[10,-70,-4,0,sc(4,5)],[22,0,-8,0,sc(2,2)],[14,44,-10,0,sc(2,5)],[14,-40,-6,0,sc(4,5)],[10,0,0,R,sc(2,2)],[7,0,0,G,sc(0,5)],[24,0,-6,K,sc(2,5)],[14,-56,0,0,sc(4,5)],[14,52,6,0,sc(4,5)],[22,0,10,0,sc(2,4)],[12,34,0,K,sc(2,2)],[16,-34,-8,0,sc(2,5)],[28,0,-6,0,sc(6,5)],[14,24,0,0,sc(2,2)],[44,0,0,0,sc(2,2)]] },
    { name: 'Neon Tokyo', tag: 'Wet streets, hot lights', theme: 6, tod: 2, weather: 1, traffic: 8, rival: 5, rivalSpeed: 80, time0: 60, timeCheck: 30, width: 11, seed: 79,
      intro: 'Tokyo in the rain. The road shines like a mirror and the neon signs blur by. Kasumi owns these streets. Keep it smooth and keep your nerve.',
      outro: 'Kasumi bows. You finished ahead of the best driver in Japan. One road left: the Sahara, and Calloway himself.',
      pieces: [[26,0,0,W,sc(7,7)],[16,26,0,W,sc(3,7)],[14,-32,0,K|W,sc(7,3)],[24,0,4,W,sc(7,7)],[12,44,0,W,sc(3,3)],[12,-44,0,W,sc(3,3)],[10,0,0,R,sc(6,6)],[7,0,0,G,sc(5,5)],[22,0,-4,W,sc(7,7)],[14,-36,0,K|W,sc(7,3)],[14,36,0,W,sc(3,7)],[28,0,0,B|W,sc(5,5)],[16,-50,0,W,sc(3,3)],[16,50,0,W,sc(7,7)],[22,0,0,K|W,sc(7,7)],[10,0,0,R,sc(6,6)],[7,0,0,G,sc(5,5)],[24,0,0,W,sc(3,3)],[14,32,0,W,sc(7,3)],[14,-32,0,K|W,sc(3,7)],[18,0,0,W,sc(7,7)],[40,0,0,W,sc(7,7)]] },
    { name: 'Sahara Finale', tag: 'Calloway, the pyramids and the Comet', theme: 7, tod: 3, weather: 0, traffic: 3, rival: 8, rivalSpeed: 86, time0: 64, timeCheck: 30, width: 12, seed: 97,
      intro: 'Egypt at sunrise. Calloway is here in the Black Comet. The last road is straight, fast and full of jumps. Win it and the prize is yours.',
      outro: 'You crossed the line first. Calloway hands over the keys, and the Black Comet is yours. Coast to Coast champion.',
      pieces: [[36,0,0,0,sc(1,1)],[22,18,0,0,sc(1,4)],[18,-20,4,0,sc(4,1)],[34,0,6,K,sc(1,1)],[10,0,0,R,sc(1,1)],[8,0,0,G,sc(0,0)],[30,0,-4,0,sc(1,6)],[16,36,0,0,sc(4,4)],[16,-36,0,0,sc(4,4)],[28,0,0,K,sc(1,1)],[22,0,8,0,sc(2,2)],[10,0,0,R,sc(1,1)],[8,0,0,G,sc(0,0)],[30,0,-6,0,sc(1,1)],[16,-30,0,K,sc(4,1)],[16,40,0,0,sc(1,4)],[34,0,0,0,sc(1,1)],[10,0,0,R,sc(1,1)],[9,0,0,G,sc(0,0)],[26,0,0,K,sc(1,1)],[18,-18,4,0,sc(1,2)],[50,0,0,0,sc(6,6)]] }
];
/* per-stage rules (stage head bytes 68..73): song 0 = auto by theme else 1..6; solid; wreck/stall/music/sfx percentages (100 = standard, byte 0 = default) */
C.SONGS = ['Auto (by theme)', 'Open Road', 'Dust Devil', 'Switchback', 'Neon Dusk', 'Garage Lounge', 'Photo Finish'];
C.RULE_DEFAULTS = { song: 0, solid: 1, wreckPct: 100, stallPct: 100, musVol: 100, sfxVol: 100 };
const pctByte = v => (v == null || v === 100) ? 0 : Math.max(0, Math.min(200, Math.round(+v))) + 1;
const pctOf = b => b === 0 ? 100 : Math.min(200, b - 1);
C.DEFAULT = { title: 'GET AWAY DRIVERS', difficulty: 1, units: 0, cars: C.CARS, stages: C.STAGES };

const wstr = (dst, off, s, n) => { const t = String(s == null ? '' : s).slice(0, n - 1); for (let i = 0; i < t.length; i++) dst[off + i] = t.charCodeAt(i) & 127; };
const rstr = (b, off, n) => String.fromCharCode(...b.slice(off, off + n)).replace(/\0.*$/, '');
const clamp = (v, a, b) => Math.max(a, Math.min(b, v | 0));

/* payload for the CR64 section, and the story text section */
C.encode = G => {
    G = G || C.DEFAULT;
    const cars = (G.cars || C.CARS).slice(0, C.MAX_CARS), stages = (G.stages || C.STAGES).slice(0, C.MAX_STAGES);
    if (cars.length < 2) throw new Error('need at least 2 cars');
    if (stages.length < 1) throw new Error('need at least 1 stage');
    let size = C.HEAD_BYTES + cars.length * C.CAR_BYTES;
    stages.forEach(s => { size += C.STAGE_HEAD + C.PIECE_BYTES * Math.min(C.MAX_PIECES, s.pieces.length); });
    const out = new Uint8Array(size), dv = new DataView(out.buffer);
    out.set([...'CR64'].map(c => c.charCodeAt(0)), 0); out[4] = C.VERSION; out[5] = cars.length; out[6] = stages.length;
    out[7] = clamp(G.difficulty == null ? 1 : G.difficulty, 0, 2); out[8] = G.units ? 1 : 0; wstr(out, 9, G.title || 'GET AWAY DRIVERS', 23);
    let o = C.HEAD_BYTES;
    cars.forEach(c => {
        wstr(out, o, c.name, 16); out[o + 16] = clamp(c.style, 0, 5); out[o + 17] = clamp(c.top, 40, 160); out[o + 18] = clamp(c.accel, 10, 100);
        out[o + 19] = clamp(c.grip, 10, 100); out[o + 20] = clamp(c.weight, 10, 100); out[o + 21] = clamp(c.nitro, 0, 100); out[o + 22] = clamp(c.unlock || 0, 0, 2);
        for (let k = 0; k < 4; k++) dv.setUint16(o + 24 + k * 2, (c.colors && c.colors[k] != null ? c.colors[k] : 0x4210) & 0x7fff, true);
        o += C.CAR_BYTES;
    });
    stages.forEach(s => {
        const n = Math.min(C.MAX_PIECES, s.pieces.length);
        wstr(out, o, s.name, 24); wstr(out, o + 24, s.tag, 32);
        out[o + 56] = clamp(s.theme, 0, 7); out[o + 57] = clamp(s.tod, 0, 3); out[o + 58] = clamp(s.weather, 0, 4); out[o + 59] = clamp(s.traffic, 0, 9);
        out[o + 60] = clamp(s.rival, 0, cars.length - 1); out[o + 61] = clamp(s.rivalSpeed, 30, 120); out[o + 62] = clamp(s.time0, 20, 250); out[o + 63] = clamp(s.timeCheck, 10, 120);
        out[o + 68] = clamp(s.song || 0, 0, 6); out[o + 69] = s.solid === 0 || s.solid === false ? 1 : 0; out[o + 70] = pctByte(s.wreckPct); out[o + 71] = pctByte(s.stallPct); out[o + 72] = pctByte(s.musVol); out[o + 73] = pctByte(s.sfxVol);
        out[o + 64] = clamp(s.width, 6, 20); out[o + 65] = n; dv.setUint16(o + 66, (s.seed || 1) & 0xffff, true);
        let p = o + C.STAGE_HEAD;
        for (let i = 0; i < n; i++) { const q = s.pieces[i]; out[p] = clamp(q[0], 2, 255); out[p + 1] = clamp(q[1], -127, 127) & 255; out[p + 2] = clamp(q[2], -127, 127) & 255; out[p + 3] = q[3] & 255; out[p + 4] = q[4] & 255; p += C.PIECE_BYTES; }
        o = p;
    });
    return out;
};
C.encodeStory = G => {
    const stages = ((G || C.DEFAULT).stages || C.STAGES).slice(0, C.MAX_STAGES), per = C.STORY_INTRO + C.STORY_OUTRO, out = new Uint8Array(stages.length * per);
    stages.forEach((s, i) => { wstr(out, i * per, s.intro, C.STORY_INTRO); wstr(out, i * per + C.STORY_INTRO, s.outro, C.STORY_OUTRO); });
    return out;
};
C.parse = b => {
    b = b instanceof Uint8Array ? b : new Uint8Array(b); const dv = new DataView(b.buffer, b.byteOffset, b.byteLength);
    if (rstr(b, 0, 4) !== 'CR64') throw new Error('not a CR64 payload');
    const G = { version: b[4], difficulty: b[7], units: b[8], title: rstr(b, 9, 23), cars: [], stages: [] }; let o = C.HEAD_BYTES;
    for (let i = 0; i < b[5]; i++) { G.cars.push({ name: rstr(b, o, 16), style: b[o + 16], top: b[o + 17], accel: b[o + 18], grip: b[o + 19], weight: b[o + 20], nitro: b[o + 21], unlock: b[o + 22], colors: [0, 1, 2, 3].map(k => dv.getUint16(o + 24 + k * 2, true)) }); o += C.CAR_BYTES; }
    for (let i = 0; i < b[6]; i++) {
        const s = { name: rstr(b, o, 24), tag: rstr(b, o + 24, 32), theme: b[o + 56], tod: b[o + 57], weather: b[o + 58], traffic: b[o + 59], rival: b[o + 60], rivalSpeed: b[o + 61], time0: b[o + 62], timeCheck: b[o + 63], width: b[o + 64], seed: dv.getUint16(o + 66, true), song: b[o + 68] > 6 ? 0 : b[o + 68], solid: b[o + 69] ? 0 : 1, wreckPct: pctOf(b[o + 70]), stallPct: pctOf(b[o + 71]), musVol: pctOf(b[o + 72]), sfxVol: pctOf(b[o + 73]), pieces: [] };
        let p = o + C.STAGE_HEAD; for (let k = 0; k < b[o + 65]; k++) { s.pieces.push([b[p], (b[p + 1] << 24) >> 24, (b[p + 2] << 24) >> 24, b[p + 3], b[p + 4]]); p += C.PIECE_BYTES; }
        G.stages.push(s); o = p;
    }
    return G;
};
C.stageLength = s => s.pieces.reduce((a, p) => a + p[0] * 8, 0);
/* NRGDATA1 block: CR64 + CRST sections (+ any extra sections). Same wrapper the other N64 engines use. */
C.wrap = (secs) => {
    const hdr = 20 + 12 * secs.length; let off = (hdr + 15) & ~15; const offs = secs.map(([, d]) => { const o = off; off = (off + d.length + 15) & ~15; return o; });
    const total = off, block = new Uint8Array(total), dv = new DataView(block.buffer);
    block.set([...'NRGDATA1'].map(c => c.charCodeAt(0)), 0); dv.setUint32(12, total, true); dv.setUint32(16, secs.length, true);
    secs.forEach(([id, d], k) => { block.set([...id].map(c => c.charCodeAt(0)), 20 + k * 12); dv.setUint32(24 + k * 12, offs[k], true); dv.setUint32(28 + k * 12, d.length, true); block.set(d, offs[k]); });
    return block;
};
C.build = P => {
    const G = (P && P.race && P.race.n64) || (P && P.cars && P.stages ? P : null) || C.DEFAULT;
    const pay = C.encode(G), story = C.encodeStory(G);
    return { block: C.wrap([['CR64', pay], ['CRST', story]]), cars: (G.cars || C.CARS).length, stages: (G.stages || C.STAGES).length, bytes: pay.length + story.length };
};
if (typeof module !== 'undefined') module.exports = C; else root.NRCruise64 = C;
})(typeof window !== 'undefined' ? window : globalThis);
