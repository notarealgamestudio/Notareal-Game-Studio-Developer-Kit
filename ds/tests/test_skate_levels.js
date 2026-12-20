/* The four Glorified Crew levels are project data: they are created, normalised, edited and written to the SKLV
 * section from P.dsLevels, not from a constant in kit/nrkit.js.
 *   node ds/tests/test_skate_levels.js
 */
const NR = require('../kit/nrkit.js');
let ok = 0, bad = 0;
const t = (n, c, m) => { if (c) { ok++; } else { bad++; console.log('FAIL ' + n + (m ? ': ' + m : '')); } };
const P = () => ({ meta: { title: 'Glorified Crew' }, arcade: { mode: 'skate', cfg: { campaign: 'glorified' } } });
function sections(block) {
    const dv = new DataView(block.buffer, block.byteOffset, block.byteLength), out = {};
    for (let i = 0; i < dv.getUint32(16, true); i++) {
        const o = 20 + i * 12, id = String.fromCharCode(...block.subarray(o, o + 4));
        out[id] = { at: dv.getUint32(o + 4, true), size: dv.getUint32(o + 8, true) };
    }
    return { secs: out, dv };
}
const str = (b, o, n) => String.fromCharCode(...b.subarray(o, o + n)).replace(/\0.*$/, '');
const s16 = (dv, o) => dv.getInt16(o, true);
const u16 = (dv, o) => dv.getUint16(o, true);

/* creating them */
const p1 = P();
const list = NR.skateLevels(p1);
t('an empty project gets the four default levels', list.length === 4 && p1.dsLevels === list && list[0].title === 'NORTH CALDWELL');
t('reading twice returns the same objects (no churn)', NR.skateLevels(p1) === list && NR.skateLevels(p1)[2] === list[2]);
t('a project level is a copy, not the kit constant', (() => { const a = NR.skateLevelNew(1); a.seconds = 9; return NR.SKATE_LEVELS[1].seconds === 150; })());
t('normalising fills every field the encoder needs', (() => {
    const p = P(); p.dsLevels = [{ title: 'x' }];
    const l = NR.skateLevels(p);
    return l.length === 4 && l[0].title === 'X' && l[0].seconds >= 10 && l[0].goals.length === 3 && l[0].letters.length === 7 && l[0].c.slab.length === 3 && typeof l[0].spawn.x === 'number';
})());
t('limits are the engine limits', (() => {
    const p = P(); NR.skateLevels(p);
    const l = p.dsLevels[0];
    l.rails = Array.from({ length: 12 }, () => ({ x0: 0, z0: 0, x1: 1, z1: 1, h: .5, kind: 0 }));
    l.ramps = Array.from({ length: 9 }, () => ({ x: 0, z: 0, hw: 1, hd: 1, h: .5, kind: 0 }));
    l.obs = Array.from({ length: 5 }, () => ({ x0: 0, z0: 0, x1: 1, z1: 1, h: 1 }));
    l.letters = Array.from({ length: 12 }, () => ({ x: 0, y: 2, z: 0 }));
    NR.skateLevelFix(l, 0);
    return l.rails.length === 8 && l.ramps.length === 4 && l.obs.length === 2 && l.letters.length === 7;
})());
t('seconds and title are clamped like the record', (() => {
    const p = P(); const l = NR.skateLevels(p)[0];
    l.seconds = 9999; l.goal = -5; l.title = 'a very long level title that will not fit in 24 bytes'; NR.skateLevelFix(l, 0);
    return l.seconds === 600 && l.goal === 0 && l.title.length <= 23;
})());

/* editing them lands in the DS campaign the engine reads */
const p2 = P();
const L = NR.skateLevels(p2);
L[0].title = 'THE OLD NEIGHBORHOOD'; L[0].seconds = 240; L[0].goal = 4200;
L[0].spawn = { x: 6.5, z: -7.5 }; L[0].yaw = 90;
L[0].rails = [{ x0: -6, z0: -2, x1: 6, z1: -2, h: 1.1, kind: 2 }];
L[0].ramps = [{ x: 2, z: 3, hw: 2.5, hd: 1.5, h: 1.2, kind: 1 }];
L[0].obs = [{ x0: -8, z0: 4, x1: -6, z1: 6, h: 1.4 }];
L[0].c.slab = [10, 20, 30];
L[0].goals = [{ type: 'spin', n: 2, text: 'LAND A 720' }, { type: 'grind', n: 90, text: 'GRIND 1.5 S' }, { type: 'letters', n: 0, text: 'COLLECT LETTERS' }];
const out = NR.buildDSSkate(p2), { secs, dv } = sections(out.block);
t('the campaign writes an SKLV section', !!secs.SKLV && secs.SKLV.size === 4 + 336 * 4);
const b = out.block, o = secs.SKLV.at;
t('level 1 title is the edited one', str(b, o + 4, 24) === 'THE OLD NEIGHBORHOOD');
t('level 1 clock and score goal are the edited ones', u16(dv, o + 4 + 24) === 240 && u16(dv, o + 4 + 26) === 4200);
const pk = o + 4 + 28;
t('level 1 spawn is the edited one', (b[pk + 20] << 24 >> 24) === 13 && (b[pk + 21] << 24 >> 24) === -15 && u16(dv, pk + 22) === 90);
t('level 1 park geometry is the edited one', b[pk + 2] === 1 && s16(dv, pk + 24) === -60 && b[pk + 32] === 11 && b[pk + 33] === 2);
t('level 1 colours are the edited ones', b[pk + 11] === 10 && b[pk + 12] === 20 && b[pk + 13] === 30);
t('level 1 goals carry the edited type, amount and text', b[o + 4 + 252] === 6 && u16(dv, o + 4 + 255) === 2 && str(b, o + 4 + 261, 24) === 'LAND A 720');
t('the other three levels are still the shipped ones', str(b, o + 4 + 336, 24) === "SATRIALE'S" && u16(dv, o + 4 + 336 + 24) === 150);
t('the kit constant was not mutated by the edit', NR.SKATE_LEVELS[0].title === 'NORTH CALDWELL' && NR.SKATE_LEVELS[0].seconds === 150);

/* landmarks: project data, one per level, written as its own section so both engines place the same building */
const pLM = P(), LL = NR.skateLevels(pLM);
t('each level carries a landmark with a name, three colours, a place and a decoration', LL.every(l => l.landmark && l.landmark.name && l.landmark.wall.length === 3 && l.landmark.roof.length === 3 && l.landmark.door.length === 3 && typeof l.landmark.ahead === 'number' && typeof l.landmark.side === 'number' && NR.SKATE_LANDMARK_KEYS.includes(l.landmark.decor)));
t('the four shipped decorations are the four buildings', NR.SKATE_LANDMARK_KEYS.join(',') === 'house,deli,club,depot');
t('a level with no landmark gets the shipped one', (() => { const p = P(); p.dsLevels = [{ title: 'x' }]; const l = NR.skateLevels(p)[0]; return l.landmark.decor === 'house' && l.landmark.wall.join(',') === '198,190,172'; })());
t('landmark placement and size are clamped to the record', (() => {
    const p = P(), l = NR.skateLevels(p)[1];
    l.landmark = { ahead: 99, side: -99, width: 99, height: 0.1, decor: 'nope' };
    NR.skateLevelFix(l, 1);
    return l.landmark.ahead === 90 && l.landmark.side === -40 && l.landmark.width === 25 && l.landmark.height === 3 && l.landmark.decor === 'deli';
})());
LL[2].landmark = { name: 'THE BING', wall: [10, 20, 30], roof: [40, 50, 60], door: [70, 80, 90], ahead: -2.5, side: 11, width: 12.5, height: 7, decor: 'depot' };
const outLM = NR.buildDSSkate(pLM), secLM = sections(outLM.block).secs.SKLM;
t('the skate ROM carries an SKLM section', !!secLM && secLM.size === 4 + 40 * 4);
const lb = outLM.block, lo = secLM.at, lov = new DataView(lb.buffer, lb.byteOffset, lb.byteLength);
t('SKLM names the four landmarks in level order', str(lb, lo + 4, 16) === 'NORTH CALDWELL' && str(lb, lo + 4 + 80, 16) === 'THE BING');
t('SKLM carries the edited colours', [lb[lo + 84 + 16], lb[lo + 84 + 17], lb[lo + 84 + 18]].join(',') === '10,20,30' && [lb[lo + 84 + 19], lb[lo + 84 + 20], lb[lo + 84 + 21]].join(',') === '40,50,60');
t('SKLM carries the edited placement and size', lov.getInt16(lo + 84 + 25, true) === -25 && lov.getInt16(lo + 84 + 27, true) === 110 && lb[lo + 84 + 29] === 125 && lb[lo + 84 + 30] === 70);
t('SKLM carries the edited decoration', lb[lo + 84 + 31] === NR.SKATE_LANDMARK_KEYS.indexOf('depot'));
t('the landmark edit did not touch the kit defaults', NR.SKATE_LEVELS[2].landmark.wall.join(',') === '62,56,78');

/* reset, and the export defaults */
t('reset puts one level back', (() => { const p = P(); const l = NR.skateLevels(p); l[2].title = 'CHANGED'; NR.skateLevelReset(p, 2); return p.dsLevels[2].title === 'BADA BING'; })());
t('a separate park section is still written alongside the campaign', (() => {
    const p = P(); p.skatepark = Object.assign({ on: true }, NR.SKATE_NEW(1));
    const s = sections(NR.buildDSSkate(p).block).secs;
    return !!s.SKLV && !!s.SKPK;
})());
t('no campaign, no SKLV', (() => {
    const p = P(); p.arcade.cfg = {};
    return !sections(NR.buildDSSkate(p).block).secs.SKLV;
})());

/* every neighbourhood but the mall has a quarter pipe: the level's `qh` is the wall ramp both ROM engines build
   at |z| = AZ - 2.2 m, and the DS skater has to be able to reach that far back. */
t('three of the four neighbourhoods have a quarter pipe', (() => {
    const L = NR.skateLevels(P());
    return L.map(l => l.qh).join(',') === '2.2,2.2,3,2.2';
})());
t('the quarter pipe height is written into the park record', (() => {
    const p = P(), L = NR.skateLevels(p); L[0].qh = 2.2;
    const out = NR.buildDSSkate(p), { secs } = sections(out.block), o = secs.SKLV.at;
    return out.block[o + 4 + 28 + 1] === 22;
})());
t('the DS skater can reach a campaign level\'s quarter pipes', (() => {
    const c = require('fs').readFileSync(require('path').join(__dirname, '..', 'engine', 'skate3d', 'source', 'skate3d.c'), 'utf8');
    return /if \(sz < -\(AZ - 1\.2f\)\) sz = -\(AZ - 1\.2f\); if \(sz > AZ - 1\.2f\) sz = AZ - 1\.2f;/.test(c);
})());

/* The shipping .nds is patched into the prebuilt DS engine template (engine/skate3d/nr_skate3d.nds, built at
   34c3256c), and that binary's movement code still clamps the skater to |z| <= 15 m - the AZ - 1.2f clamp above is
   only in the C source, which this machine cannot assemble into a ROM. A wall ramp at AZ - 2.2 m = 31.8 m is
   therefore decoration on a DS, so every neighbourhood also carries one tall steep spine inside the band: ride up
   it, the ground stops rising at the top, and the engine's ramp launch throws the skater. */
const BAND = 14.6;                                        /* 15 m clamp, less the run-up so the top is comfortably reachable */
t('every neighbourhood has a launch ramp the DS can reach', (() => {
    const L = NR.skateLevels(P());
    return L.every(l => (l.ramps || []).some(r => r.h >= 2.5 && Math.abs(r.z) <= BAND));
})());
t('the launch ramp is steep enough for the ramp launch', (() => {
    const L = NR.skateLevels(P());
    return L.every(l => (l.ramps || []).some(r => r.h >= 2.5 && r.h / r.hd >= 0.6));
})());
t('the launch ramp is written into the campaign record', (() => {
    const p = P(), L = NR.skateLevels(p)[0], i = L.ramps.findIndex(r => r.h >= 2.5), r0 = 120 + i * 10;
    const out = NR.buildDSSkate(p), { secs } = sections(out.block), o = secs.SKLV.at + 4 + 28, b = out.block;
    return i >= 0 && b[o + r0 + 4] === Math.round(L.ramps[i].hw * 10) && b[o + r0 + 5] === Math.round(L.ramps[i].hd * 10)
        && b[o + r0 + 6] === Math.round(L.ramps[i].h * 10) && b[o + r0 + 7] === L.ramps[i].kind;
})());
t('the launch ramp is a spine, the shape the DS launch code expects', (() => {
    const L = NR.skateLevels(P());
    return L.every(l => (l.ramps || []).some(r => r.h >= 2.5 && r.kind === 0));
})());

console.log('skate campaign levels: ' + ok + ' passed, ' + bad + ' failed so far');

/* the editor side: the panel exists, is built into the page, and is mounted in both places a person looks */
const fs = require('fs'), path = require('path');
const src = f => fs.readFileSync(path.join(__dirname, '..', 'editor', f), 'utf8');
t('the level panel is mounted in the park builder', /skateLevelsPanel\(\)/.test(src('editor_skatepark.js')));
t('the level panel is offered in the skate game section', /skateLevelsPanel\(true\)/.test(src('editor_templates.js')));
t('the panel edits title, clock, score goal, spawn, park and goals', (() => { const s = src('editor_skatelevels.js'); return /Clock \(seconds\)/.test(s) && /Score goal/.test(s) && /Spawn:/.test(s) && /Park from:/.test(s) && /SKATE_GOAL_TYPES/.test(s) && /qh/.test(s); })());
t('the panel places and recolours the landmark', (() => { const s = src('editor_skatelevels.js'); return /Landmark:/.test(s) && /SKATE_LANDMARK_DECORS/.test(s) && /ahead of spawn m/.test(s) && /left of spawn m/.test(s) && /frontage m/.test(s); })());
t('the level plan draws the landmark', /the landmark, placed the way both engines place it/.test(src('editor_skatelevels.js')));
t('the new editor file is in the bundle list', /editor_skatelevels\.js/.test(fs.readFileSync(path.join(__dirname, '..', 'editor', 'build_editor.py'), 'utf8')));
t('the skate picker reads the project levels', /NRKit\.skateLevels\(P\)/.test(src('editor_templates.js')));
/* regression: the enlarged levels (ax 38, az 34) were walled off by a fixed +-15 m clamp, and the N64 build had no real vert */
t('DS skate clamps z to the arena, not a fixed 15 m', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8'); return !/sz < -15\.0f/.test(c) && /AZ - 1\.2f/.test(c); })());
t('N64 skate has vert (lip launch, apex turn, hang time)', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate64/source/skate64.c'), 'utf8'); return /vturn_done/.test(c) && /vz_air/.test(c) && /0\.0075f/.test(c); })());
t('the N64 template ROM is not older than its source', (() => { const d = path.join(__dirname, '..', 'engine/skate64'); return fs.statSync(path.join(d, 'nr_skate64_n64.z64')).mtimeMs >= fs.statSync(path.join(d, 'source/skate64.c')).mtimeMs - 5000; })());
/* WP-7.142: THPS-style live move callout and fixed spin/double-flip naming on the DS skater */
t('DS skate draws the live trick callout over the 3D top screen', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8'); return /static void trick_overlay\(void\)/.test(c) && /trick_overlay\(\);\s*glFlush\(0\);/.test(c) && /COMBO LOST/.test(c) && /COMBO %d x %d = %d/.test(c); })());
t('DS skate shows no BANKED callout and no panel behind the trick callout letters (WP-7.145)', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8'); return !/BANKED!/.test(c) && !/BASE %d  x %d TRICKS/.test(c) && !/ov_rect\s*\(/.test(c) && !/POLY_ALPHA\(29\)/.test(c) && /static void trick_overlay\(void\)/.test(c) && /glBindTexture\(0, ov_font_tex\)/.test(c); })());
t('DS skate names spins FS/BS and uses the measured 6.0 vert rate', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8'); return /spin_side\(float s\) \{ return s < 0 \? "FS" : "BS"; \}/.test(c) && /spin_name\(b, sizeof b, half, air_last, spin\)/.test(c) && /vert \? CF\.spin_vert/.test(c) && /0\.0140f, 6\.0f, 0\.50f/.test(c); })());
t('DS skate names double and triple flips once from the base flip', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8'); return /static const Trick \*double_flip/.test(c) && /double_flip\(ft\)/.test(c) && /trick_by_input\(TT_FLIP, 17\)/.test(c) && /trick_by_input\(TT_FLIP, 18\)/.test(c) && !/flip_trick\([^;]*again/.test(c); })());
t('DS skate clears spin state on bail and at the start of each air', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8'); return /spin = 0; spin_acc = 0; air_last\[0\] = 0;/.test(c) && /air_t == 1\) \{ bflip_n = 0; spin_acc = 0; air_att = 0;/.test(c); })());
/* WP-7.143: cut scene dialogue portraits come from the owner's photos, and the 3D wraps use 128px maps with new hair */
t('DS skate cut scene dialogue uses the photo portraits, not the face wrap crop', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8'); return /SKPORTRAIT_TAB\[face\]/.test(c) && /SKPORTRAIT_W/.test(c) && !/face_to_portrait\(SKFACE_TAB\[face\]/.test(c) && /load_tex\(SKFACE_TAB\[who\], SKFACE_W, SKFACE_W, 1\)/.test(c) && /lk->face2x = 1;/.test(c); })());
t('DS skate face generator builds 128px wraps and 92px portraits from the cut scene photos, now seven skaters with Adriana and Feech', (() => { const g = fs.readFileSync(path.join(__dirname, '..', 'tools/gen_skate_faces.py'), 'utf8'); const h = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate_faces.h'), 'utf8'); return /tony cutscene\.jpg/.test(g) && /Chris cutscene\.webp/.test(g) && /Juniorcutscene\.webp/.test(g) && /vito cutscenes\.jpg/.test(g) && /paulir cutscene 2\.jpg/.test(g) && /Adriana_La_Cerva cutscene\.jpg/.test(g) && /feech cut scene\.webp/.test(g) && /glasses_junior/.test(g) && /SKFACE_W 128/.test(h) && /SKPORTRAIT_W 92/.test(h) && /SKFACE_0\[16384\]/.test(h) && /SKPORTRAIT_0\[8464\]/.test(h) && /SKFACE_6\[16384\]/.test(h) && /SKPORTRAIT_6\[8464\]/.test(h) && (h.match(/SKFACE_\d\[16384\]/g) || []).length === 7 && (h.match(/SKPORTRAIT_\d\[8464\]/g) || []).length === 7; })());
/* WP-7.144: four curvy Bada Bing dancers with ICW female-wrestler builds and strip-club moves; one follows the player, three follow other dancers at human speed on the ground */
t('DS skate Bada Bing has four curvy dancers with ICW builds and strip-club moves', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8'); return /#define DANCER_N 4/.test(c) && /bld\[DANCER_N\] = \{ 1\.24f, 1\.28f, 1\.22f, 1\.26f \}/.test(c) && /static const u8 hs\[DANCER_N\] = \{ HAIR_CURLY, HAIR_LONG, HAIR_PONY, HAIR_BUN \}/.test(c) && /dancer_move_pose/.test(c) && /dancer_dance_pose/.test(c) && /0\.80f \* h - 0\.04f \* c/.test(c) && /0\.86f \* h - 0\.14f \* k \* h/.test(c); })());
t('DS skate Bada Bing dancers follow like Pac-Man ghosts at human speed on the ground', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8'); return /if \(k == 0\)/.test(c) && /Dancer \*l = &DN\[k - 1\]/.test(c) && /want = dist > stop \? \(k == 0 \? 0\.032f : 0\.030f\) : 0/.test(c) && /static float dancer_ground/.test(c) && /dancer_ground\(d->x, d->z\)/.test(c) && !/Walker WK\[/.test(c) && !/wk_world\(/.test(c) && /d->avoid = 28/.test(c); })());
/* WP-7.146: two-storey mall with stores both sides, food court, BALCONY GAP and dancer shoppers */
t('DS skate mall data is a 76 x 68 m arena with two ground rails and no park ramps or blocks', (() => { const m = NR.SKATE_MALL; return m.arena.ax === 38 && m.arena.az === 34 && m.spawn.z > 15 && m.rails.length === 2 && m.ramps.length === 0 && m.obs.length === 0; })());
t('DS skate mall geometry has storefront bays on both sides, skylights, six food stalls, tables and signs', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8'); const a0 = c.indexOf('static void geo_mall(void)'); const g = c.slice(a0, c.indexOf('\nstatic ', a0 + 30)); return /for \(int i = 0; i < 8; i\+\+\)/.test(g) && /FOOD COURT/.test(g) && /THE MALL/.test(g) && /BOOKS/.test(g) && /TOYS/.test(g) && /for \(int i = 0; i < 6; i\+\+\)/.test(g) && /for \(int i = 0; i < 4; i\+\+\)/.test(g) && /mall_sign_x/.test(g) && /skylight/i.test(g) && /window|pane/i.test(g); })());
t('DS skate mall has open-to-below balcony decks, four escalators and four rails in xtras_setup/load_park', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8'); const x = c.slice(c.indexOf('case 4: {', c.indexOf('static void xtras_setup')), c.indexOf('static float surf(', c.indexOf('static void xtras_setup'))); return /XB\[nXB\+\+\] = \(XBox\)\{ -14\.6f, -19\.0f, -8\.6f, 25\.8f, D, 1 \}/.test(x) && /XB\[nXB\+\+\] = \(XBox\)\{ 8\.6f, -19\.0f, 14\.6f, 25\.8f, D, 1 \}/.test(x) && (x.match(/xw_add\([^;]*?12\.5f, 20\.5f, D, 0, 0, 0, (?:-1|1)\)/g) || []).length === 4 && (() => { const lp = c.indexOf('if (is_mall) {   /* the open balcony railings'); return (c.slice(lp, c.indexOf('\n    }', lp)).match(/4\.2f, 0 \};/g) || []).length === 4; })(); })());
t('DS skate mall balcony drop awards BALCONY GAP, and bails/setup clear the drop flag', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8'); return /if \(air_t == 1 && is_mall && sy > 2\.4f\) mall_drop = 1;/.test(c) && /if \(is_mall && mall_drop\) \{ if \(sy < 2\.0f\) add_trick\("BALCONY GAP", 1500\); mall_drop = 0; \}/.test(c) && /call_bank = 2;[^\n]*mall_drop = 0;/.test(c) && /nXG = 0; gap_in = -1; mall_drop = 0;/.test(c) && /mall_drop = 0;[^\n]*walkers_reset\(\); shoppers_reset\(\);/.test(c); })());
t('DS skate mall has four dancer shoppers that reuse the Bada Bing looks and tick/draw only in the mall', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8'); return /#define SHOPPER_N 4/.test(c) && /draw_wrestler\(&walker_look\[k\], 0, 0, s->yaw, &p, 40 \+ k\)/.test(c) && /if \(is_mall\) \{ shoppers_tick\(\); guards_tick\(\); \}/.test(c) && /if \(!scene && is_mall\) \{ mall_dyn\(\); guards_draw\(\); shoppers_draw\(\); \}/.test(c) && /shoppers_reset\(\)/.test(c); })());
/* WP-7.150: four unlockable skaters open four new levels; Adriana and Feech unlock when all four are open */
t('the four unlockable levels are data in the kit: State Penitentiary, Mountain Trail, Movie Theater, Leather and Lace', (() => { const U = NR.SKATE_UNLOCK_LEVELS; return Array.isArray(U) && U.length === 4 && U.every(l => l.arena.ax === 38 && l.arena.az === 34 && l.qh === 0 && l.goals.length === 3 && l.letters.length === 7) && U.map(l => l.title).join('|') === 'STATE PENITENTIARY|MOUNTAIN TRAIL|MOVIE THEATER|LEATHER AND LACE' && U[0].spawn.z === 18 && U[1].spawn.z === -27 && U[2].rails.length === 2 && U[3].spawn.z === 20; })());
t('the DS builder packs nine campaign levels (four neighbourhoods, the mall and the four unlockable levels)', (() => { const block = NR.buildDSSkate(P(), { campaign: true, levels: NR.skateLevels(P()).concat([NR.SKATE_MALL], NR.SKATE_UNLOCK_LEVELS) }).block; const { secs, dv } = sections(block), o = secs.SKLV.at; const title = i => str(block, o + 4 + i * 336, 24); return secs.SKLV.size === 4 + 9 * 336 && block[o] === 9 && title(4) === 'THE MALL' && title(5) === 'STATE PENITENTIARY' && title(8) === 'LEATHER AND LACE'; })());
t('the builder script appends the mall and the unlockable levels to the DS SKLV', (() => { const s = fs.readFileSync(path.join(__dirname, '..', 'tools', 'build_soprano.js'), 'utf8'); return /NR\.skateLevels\(P\)\.concat\(\[NR\.SKATE_MALL\], NR\.SKATE_UNLOCK_LEVELS\)/.test(s); })());
t('DS skate save v2 holds nine levels, 20 bits of skater progress and migrates the 41-byte V1 save', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8'); return /#define SV_LV 9/.test(c) && /u32 hi\[SV_LV\]; u8 goals\[SV_LV\], stb\[3\], clean\[2\], gab\[2\], flags, skdone\[3\], crc;/.test(c) && /SvV1/.test(c) && /SvOld/.test(c) && /sv_from_v1/.test(c) && /sv_from_old/.test(c) && /sv_st_pack/.test(c) && /sv_clean_bits\(\)/.test(c) && /SV_LV \* 3 \+ SV_LV \* 2/.test(c); })());
t('DS skate unlocks: each of Junior, Paulie, Chris, Vito opens his own level after levels 0..4, Adriana and Feech need all four (WP-7.155)', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8'); return /static int sk_has5\(int sk\) \{ int b = \(sk - 1\) \* 5; return \(\(sk_done >> b\) & 31\) == 31; \}/.test(c) && /if \(sk_has5\(1\) && sk_has5\(2\) && sk_has5\(3\) && sk_has5\(4\)\) n = 7;/.test(c) && /if \(n > 5 && !\(sk_has5\(1\) \|\| sk_has5\(2\) \|\| sk_has5\(3\) \|\| sk_has5\(4\)\)\) n = 5;/.test(c) && /if \(n > 6 && !\(sk_has5\(2\) \|\| sk_has5\(3\) \|\| sk_has5\(4\)\)\) n = 6;/.test(c) && /if \(n > 7 && !\(sk_has5\(3\) \|\| sk_has5\(4\)\)\) n = 7;/.test(c) && /if \(n > 8 && !sk_has5\(4\)\) n = 8;/.test(c) && /sk_done \|= 1u << \(\(skater_sel - 1\) \* 5 \+ CAMP_I\)/.test(c) && /static const char \*const SKN\[7\] = \{ "TONY", "JUNIOR", "PAULIE", "CHRIS", "VITO", "ADRIANA", "FEECH" \}/.test(c); })());
t('DS skate builds the four new levels in code: Penitentiary, Mountain Trail, Movie Theater and Leather and Lace', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8'); return /static void geo_prison\(void\)/.test(c) && /static void geo_mountain\(void\)/.test(c) && /static void geo_cinema\(void\)/.test(c) && /static void geo_leather\(void\)/.test(c) && /static float bowl_h\(float x, float z\)/.test(c) && /static const Rail MRAIL\[8\]/.test(c) && /is_prison && x > -18\.0f && x < -2\.0f && z > -4\.0f && z < 8\.0f/.test(c) && /is_mountain \? \(AZ - z\) \* 0\.11f : 0/.test(c) && /static const float IVY\[3\]\[4\]/.test(c); })());
t('DS skate creates the four new levels\' gaps, kickers, deck and rails', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8'); const x = c.slice(c.indexOf('static void xtras_setup'), c.indexOf('static float surf(', c.indexOf('static void xtras_setup'))); return /"WEIGHT BENCH GAP", 2000, 0/.test(x) && /"INTERIOR DECORATOR GAP", 2500, 0/.test(x) && /"MOVIE DEBUT GAP", 2500, 1/.test(x) && /xw_add\(7\.0f, 10\.0f, -2\.0f, 2\.0f, 0\.0f, 1\.0f, 1, 24, 0\)/.test(x) && /xw_add\(-3\.0f, 3\.0f, 21\.0f, 24\.6f, 0\.0f, 1\.3f, 0, 28, 0\)/.test(x) && /xw_add\(-4\.0f, 4\.0f, -4\.0f, 0\.0f, 1\.3f, 0\.0f, 0, 26, 0\)/.test(x) && /XB\[nXB\+\+\] = \(XBox\)\{ -26\.0f, -12\.0f, -22\.0f, 12\.0f, 1\.05f, 0 \}/.test(x) && /XB\[nXB\+\+\] = \(XBox\)\{ 16\.0f, 0\.0f, 30\.0f, 14\.0f, 0\.6f, 0 \}/.test(x) && /if \(is_prison\) \{   \/\* the four pool coping bars/.test(c) && /if \(is_mountain\) for \(int i = 0; i < 8 && nrl < 16; i\+\+\) rl\[nrl\+\+\] = MRAIL\[i\];/.test(c) && /if \(is_leather\) \{   \/\* the bar-top rail and the three rails round the stage/.test(c); })());
t('DS skate adds the level features: poison ivy, pool coping chains, sniper bail, film reels and the dance floor bonus', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8'); return /if \(ivy_t > 0\) \{/.test(c) && /ivy_t = 30; spd \*= 0\.90f;/.test(c) && /POISON IVY IS ITCHY/.test(c) && /POISON IVY!/.test(c) && /for \(int q = 0; q < 2; q\+\+\) \{ u32 bt = IB\[\(rv >> \(q \* 5\)\) & 7\]; kd \|= bt & ~kh; kh \|= bt; \}/.test(c) && /SNIPER! NO ESCAPE!/.test(c) && /r->kind == 2 && \(kh & KEY_X\) && \(t <= 0\.0f \|\| t >= 1\.0f\)/.test(c) && /static const char \*pick_word\(void\) \{ return PICK_STYLE \? PICK_WORD : \(is_cinema \? "FILM REELS" : "GABAGOOL"\); \}/.test(c) && /ALL FILM REELS! \+3000/.test(c) && /map_sc = \(is_mall \|\| is_new\) \? 1\.75f : 3\.5f;/.test(c) && /if \(!scene && is_cinema\) patrons_draw\(\);/.test(c) && /if \(!scene && is_leather\) leather_dyn\(\);/.test(c) && /if \(!scene && is_prison\) prison_dyn\(\);/.test(c) && /if \(!scene && is_mountain\) mountain_dyn\(\);/.test(c) && /if \(is_cinema\) patrons_tick\(\);/.test(c); })());
t('DS skate draws the new levels\' landmarks, audience and signs: CHRIS\'S DEBUT, film reels, leathermen, weight bench and SUV', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8'); return /CHRIS'S DEBUT/.test(c) && /LEATHER AND LACE/.test(c) && /STATE PEN/.test(c) && /MOUNTAIN TRAIL/.test(c) && /MOVIE THEATER/.test(c) && /d->chest_hair = i < 3 \? 1 : 0; d->hat = \(i == 1 \|\| i == 4\); d->chaps = i == 0; d->shorts = i == 2;/.test(c) && /static Look pat_look\[4\], leather_look\[5\], lift_look\[2\], suv_look;/.test(c) && /make_lv_npcs\(\);/.test(c) && /add_trick\("DANCE FLOOR", 300\)/.test(c) && /static void leather_dyn\(void\)/.test(c) && /static void prison_dyn\(void\)/.test(c) && /static void mountain_dyn\(void\)/.test(c); })());
t('DS skate has seven skater styles: Adriana in red with blonde-highlight hair and Feech in brown and charcoal', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8'); return /case 5: \/\* Adriana/.test(c) && /case 6: \/\* Feech/.test(c) && /lk->fem = 1; lk->top = RGB15\(31, 6, 8\)/.test(c) && /lk->bikini = 1; lk->shorts = 1; lk->sleeveless = 1; break;/.test(c) && /lk->top = RGB15\(16, 12, 8\); lk->pants = RGB15\(10, 10, 12\)/.test(c) && /SKFACE_TAB\[7\]/.test(c) && /SKPORTRAIT_TAB\[7\]/.test(c) && /static int ftex\[7\]/.test(c) && /if \(who < 0 \|\| who > 6\) who = 0;/.test(c); })());
t('DS skate cut scenes follow the chosen skater: alternate lines for every lead, two-line intros for the four new levels', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8'); return /static const CsTalk CS_ALT\[7\]\[4\]/.test(c) && /static const char \*const CS_NEW_OWN\[4\]/.test(c) && /static const char \*const CS_NEW_LEAD\[4\]/.test(c) && /static const char \*const CS_LVL\[9\]/.test(c) && /cs_lead = \(skater_sel > 0 && skater_sel <= 6 && skater_sel != cs_owner\) \? skater_sel : 0;/.test(c) && /int nline = is_new \? 2 : 4/.test(c) && /if \(!CAMP_N \|\| lvl < 0 \|\| lvl >= 9 \|\| lvl == 4\) return;/.test(c) && /cs_dialog_paint\(CS_LVL\[lvl\], speaker, face, face == 0, tk->text, li, nline\);/.test(c) && /int talking = cs_talkwho;/.test(c); })());
t('DS skate results announce a new level or Adriana and Feech, and the debug boot jumps straight into a level', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8'); return /int open0 = levels_open\(\), unl0 = sk_unlocked\(\);/.test(c) && /int open1 = levels_open\(\), unl1 = sk_unlocked\(\);/.test(c) && /"NEW LEVEL: %s!", level_name\(open1 - 1\)/.test(c) && /"ADRIANA AND FEECH UNLOCKED!"/.test(c) && /"%s %d\/5 - 5\/5 OPENS %s"/.test(c) && /CLEAN %d\/9  GABAGOOL %d\/9/.test(c) && /CLEAN %d\/9%s/.test(c) && /GABAGOOL %d\/9%s/.test(c) && /#ifdef SK_TEST_LVL/.test(c) && /CAMP_I = SK_TEST_LVL;/.test(c); })());
/* WP-7.154: painted NPC face textures are cached so the DS texture RAM and palette RAM do not run out of crew face maps */
/* WP-7.155: each unlockable skater opens his own level after five levels, with the level name and the 5-level progress on screen */
t('DS skate shows the 5-level unlock progress: names the new level and counts the finished levels of each skater (WP-7.155)', (() => { const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8'); return /static int sk_n5\(int sk\)/.test(c) && /static const char \*const SK_OPENS\[5\] = \{ "", "NEW JERSEY STATE PEN", "MOUNTAIN TRAIL", "MOVIE THEATER", "LEATHER AND LACE" \}/.test(c) && /sprintf\(b, "NEW LEVEL: %s!", level_name\(open1 - 1\)\)/.test(c) && /sprintf\(b, "%s %d\/5 - 5\/5 OPENS %s", SKN\[skater_sel\], sk_n5\(skater_sel\), SK_OPENS\[skater_sel\]\)/.test(c) && /sprintf\(b, "%s 5\/5 - %s OPEN!", SKN\[skater_sel\], SK_OPENS\[skater_sel\]\)/.test(c) && /sprintf\(h, "%s 5\/5 - %s OPEN!", SKN\[skater_sel\], SK_OPENS\[skater_sel\]\)/.test(c) && /fitw\(h, 246, font_ui_bin\)/.test(c) && /sk_done = \(SK_UNLOCK_TEST == 1/.test(c); })());
/* WP-7.160: the movement items from docs/TONY_SOPRANO_MOVEMENT_REVIEW.md (3-14) reach the DS engine, N64 engine, kit and editor */
t('WP-7.160 DS builder writes the movement fields into SKCF and keeps the defaults', (() => {
    const o = NR.buildDSSkate(P()), { secs: S, dv: D } = sections(o.block), at = S.SKCF.at;
    return S.SKCF.size === 120 && u16(D, at + 18 * 2) === 100 && u16(D, at + 19 * 2) === 14 && u16(D, at + 36 * 2) === 100 &&
        u16(D, at + 37 * 2) === 100 && u16(D, at + 38 * 2) === 100 && u16(D, at + 39 * 2) === 100 && u16(D, at + 40 * 2) === 100 &&
        u16(D, at + 41 * 2) === 176 && u16(D, at + 42 * 2) === 115 && u16(D, at + 43 * 2) === 140 && u16(D, at + 44 * 2) === 600 &&
        u16(D, at + 45 * 2) === 50 && u16(D, at + 46 * 2) === 2000 && u16(D, at + 47 * 2) === 700 && u16(D, at + 48 * 2) === 60 &&
        u16(D, at + 49 * 2) === 80 && u16(D, at + 50 * 2) === 3 && u16(D, at + 51 * 2) === 75;
})());
t('WP-7.160 editor rows expose the DS movement and air/bail values', (() => {
    const s = fs.readFileSync(path.join(__dirname, '..', 'editor', 'editor_templates.js'), 'utf8');
    return /DS movement: /.test(s) && /DS air and bail: /.test(s) && /'turnRate'/.test(s) && /'pump'/.test(s) && /'landBase'/.test(s) && /'bailFrames'/.test(s);
})());
t('WP-7.160 DS engine keeps UP push, crouch charge, manual bleed, level-out, transfers, bail chain and nine stats', (() => {
    const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate3d/source/skate3d.c'), 'utf8');
    return /if \(!manual && \(kh & KEY_UP\) && !onramp && spd < scap\) spd \+= 0\.006f \* CF\.push_pow;/.test(c) &&
        /cbonus = 0\.020f \* \(crouch_t > 30 \? 30 : crouch_t\) \/ 30\.0f;/.test(c) &&
        /if \(manual\) \{ spd -= 0\.0008f;/.test(c) &&
        /if \(\(kd & KEY_R\) && !air_lv\) \{ air_lv = 1; lv_t = 24; \}/.test(c) &&
        /q180_t = 6; q180_dir = pdir;/.test(c) &&
        /if \(xfer_spine && xfer_done\) add_misc\(3\);/.test(c) &&
        /bail_getup = 15 \+ \(ah > 40 \? 20 : ah \/ 2\);[^}]*bail_tot = 22 \+ 20 \+ bail_getup;/.test(c) &&
        /#define SV_MAGIC_V2 0x53505354u/.test(c) && /stb\[4\]/.test(c) && /SvV2/.test(c) && /sv_from_v2/.test(c) && /u8 SVST\[9\];/.test(c);
})());
t('WP-7.160 N64 engine has the same movement rules ported', (() => {
    const c = fs.readFileSync(path.join(__dirname, '..', 'engine/skate64/source/skate64.c'), 'utf8');
    return /spd \+= 0\.006f \* CF\.push_pow/.test(c) && /cbonus/.test(c) && /q180_t/.test(c) && /lv_t/.test(c) && /xfer_spine/.test(c) && /bail_tot/.test(c) && /try_grind\(kh, dirx, 1\)/.test(c) && /static int try_grind\(unsigned kh, int dirx, int held\)/.test(c);
})());
/* WP-7.159: a bare stem (bass only, drums only) is not a song and must not reach the Tony Soprano DS soundtrack */
const NRM = require('../kit/nrmidi.js');
t('NRMidi.stripBare drops a bass-only and a drums-only song and keeps a full song', (() => {
    const enc = evs => { const out = []; let last = 0; for (const e of evs) { const dt = e.f - last; last = e.f; out.push(dt, e.v | (16 << 3), e.note || 60, 4); } const b = new Uint8Array(8 + out.length), dv = new DataView(b.buffer); dv.setUint32(0, evs.length, true); dv.setUint32(4, 64, true); b.set(out, 8); return b; };
    const secs = [enc([{ f: 0, v: 4, note: 45 }, { f: 8, v: 4, note: 50 }]), enc([{ f: 0, v: 0 }, { f: 8, v: 1 }]), enc([{ f: 0, v: 0 }, { f: 0, v: 4, note: 45 }, { f: 8, v: 5, note: 72 }])];
    const off = 4 + secs.length * 8; let total = off; for (const s of secs) total += (s.length + 3) & ~3;
    const sec = new Uint8Array(total), dv = new DataView(sec.buffer); sec[0] = secs.length; let o = off;
    secs.forEach((s, i) => { dv.setUint32(4 + i * 8, o, true); dv.setUint32(8 + i * 8, s.length, true); sec.set(s, o); o += (s.length + 3) & ~3; });
    const r = NRM.stripBare(sec);
    return r.dropped.join(',') === '0,1' && r.section[0] === 1;
})());
t('the shipped Tony Soprano soundtrack has nine songs and no bare track (the bass-only song is out)', (() => {
    const u8 = new Uint8Array(fs.readFileSync(path.join(__dirname, '..', 'tools', 'tony_soundtrack.musc')));
    const n = u8[0], dv = new DataView(u8.buffer, u8.byteOffset, u8.length);
    if (n !== 9 || NRM.stripBare(u8).dropped.length) return false;
    for (let i = 0; i < n; i++) { const o = dv.getUint32(4 + i * 8, true), sz = dv.getUint32(8 + i * 8, true); if (NRM.isBare(NRM.songVoices(u8.subarray(o, o + sz)))) return false; }
    return true;
})());
console.log('skate campaign levels: ' + ok + ' passed, ' + bad + ' failed');
process.exit(bad ? 1 : 0);
