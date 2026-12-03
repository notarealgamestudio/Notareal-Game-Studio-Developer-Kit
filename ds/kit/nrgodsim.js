/* nrgodsim.js - data for the DS "Cosmos Keeper" ROM (engine/godsim): a god sim that is a cross of Evolution (shape what lives in each stage), household life sims (look after the people of the later stages)
 * and incremental evolution (an idle / upgrade climb through the history of the known universe, 12 stages from the Big Bang to the Singularity).
 * G.build(P) -> { block, warnings, stats }: one GSDT section in an NRGDATA1 block. G.simulate(data, opts) is the pacing check used by the tests. */
(function (root) {
    'use strict';
    const node = typeof module !== 'undefined' && typeof require !== 'undefined', LD = node ? require('./nrlife_data.js') : root.NRLifeData, G = {};
    const rgb15 = c => (c[0] >> 3) | (c[1] >> 3) << 5 | (c[2] >> 3) << 10, up = (s, n) => String(s).toUpperCase().replace(/[^A-Z0-9 .'$!?&-]/g, '').slice(0, n);
    G.ENV = ['HOT', 'COLD', 'WET', 'DRY']; const H = 0, C = 1, W = 2, D = 3, N = 255;
    // name, era, resource, env, sky A, sky B, accent, slots, upgrades, traits (3 per slot: name, env), facts
    G.STAGES = [
        ['BIG BANG', '13.8 BYA', 'ENERGY', H, [20, 4, 40], [120, 40, 90], [255, 220, 120], ['FORCE', 'MATTER', 'SPACE'], ['QUANTUM FOAM', 'INFLATION', 'GLUON SOUP', 'QUARK SEAS', 'FIRST NUCLEI', 'COOLING GAS'], [['STRONG', H], ['WEAK', N], ['GRAVITY', C], ['QUARKS', H], ['PHOTONS', N], ['DARK STUFF', C], ['INFLATE', H], ['FLAT', N], ['CURVED', C]], ['SPACE ITSELF BEGAN EXPANDING.', 'ATOMS FORMED AFTER 380000 YEARS.']],
        ['STARS & GALAXIES', '13.6 BYA', 'HYDROGEN', H, [4, 4, 24], [40, 30, 90], [180, 200, 255], ['STAR', 'GALAXY', 'DUST'], ['GAS CLOUDS', 'PROTOSTARS', 'RED GIANTS', 'SUPERNOVAE', 'SPIRAL ARMS', 'BLACK HOLES'], [['BLUE GIANT', H], ['YELLOW DWARF', N], ['RED DWARF', C], ['SPIRAL', W], ['ELLIPTIC', D], ['IRREGULAR', N], ['CARBON', N], ['IRON', H], ['ICE', C]], ['STARS FORGED CARBON AND IRON.', 'THE MILKY WAY IS OLD AND HUGE.']],
        ['SOLAR SYSTEM', '4.6 BYA', 'MATTER', W, [6, 8, 30], [30, 60, 120], [255, 200, 90], ['ORBIT', 'CORE', 'SKY'], ['PLANETESIMALS', 'ACCRETION DISK', 'MOON IMPACT', 'OCEANS', 'ATMOSPHERE', 'MAGNETIC FIELD'], [['CLOSE', H], ['HABITABLE', W], ['FAR', C], ['IRON', N], ['MOLTEN', H], ['ROCKY', D], ['THIN', D], ['VAPOR', W], ['THICK', H]], ['THE SUN AND PLANETS FORMED 4.6 BYA.', 'A GIANT IMPACT MADE THE MOON.']],
        ['FIRST LIFE', '3.8 BYA', 'MOLECULES', H, [8, 40, 70], [20, 120, 130], [120, 255, 160], ['CELL', 'ENERGY', 'HOME'], ['AMINO ACIDS', 'RNA WORLD', 'MEMBRANES', 'DNA', 'PHOTOSYNTHESIS', 'OXYGEN SPIKE'], [['BACTERIA', H], ['ARCHAEA', C], ['ALGAE', W], ['CHEMICAL', H], ['SUNLIGHT', W], ['HEAT', D], ['VENTS', H], ['POOLS', W], ['ICE', C]], ['EARLIEST LIFE WAS SINGLE CELLS.', 'ALGAE FILLED THE AIR WITH OXYGEN.']],
        ['ANIMALS', '540 MYA', 'CELLS', W, [10, 60, 100], [30, 140, 150], [255, 150, 120], ['BODY', 'SENSE', 'LIMB'], ['SPONGES', 'JELLYFISH', 'WORMS', 'SHELLS', 'FISH', 'FIRST EYES'], [['SHELL', N], ['SPINE', W], ['SOFT', D], ['EYES', W], ['ANTENNA', D], ['SONAR', C], ['FINS', W], ['LEGS', D], ['CLAWS', H]], ['THE CAMBRIAN EXPLOSION BROUGHT EYES.', 'ANIMALS CRAWLED ONTO LAND.']],
        ['REPTILES', '230 MYA', 'BIOMASS', H, [60, 100, 160], [210, 160, 100], [120, 200, 80], ['SIZE', 'DIET', 'SKIN'], ['AMPHIBIANS', 'FERNS', 'EGGS', 'PACK HUNTERS', 'GIANT HERDS', 'FLIGHT'], [['HUGE', H], ['MEDIUM', N], ['SMALL', C], ['MEAT', H], ['PLANTS', W], ['BOTH', N], ['SCALES', D], ['FEATHERS', C], ['BARE', H]], ['DINOSAURS RULED 165 MILLION YEARS.', 'AN ASTEROID ENDED THEM 66 MYA.']],
        ['MAMMALS', '66 MYA', 'GENES', C, [90, 130, 190], [220, 220, 230], [230, 170, 90], ['COAT', 'BRAIN', 'LIMBS'], ['SHREWS', 'WARM BLOOD', 'MILK', 'FORESTS', 'PRIMATES', 'GRASPING HANDS'], [['FUR', C], ['THIN', H], ['FAT', W], ['SMALL', D], ['LARGE', C], ['SOCIAL', W], ['CLIMB', W], ['RUN', D], ['SWIM', C]], ['MAMMALS SPREAD EVERYWHERE.', 'APES CLIMBED DOWN FROM THE TREES.']],
        ['TRIBES', '300 KYA', 'FOOD', C, [10, 10, 30], [60, 40, 70], [255, 150, 40], ['TOOLS', 'FIRE', 'VOICE'], ['STONE TOOLS', 'CONTROLLED FIRE', 'HUNTING', 'CAVE ART', 'LANGUAGE', 'BURIAL RITES'], [['SPEAR', C], ['AXE', D], ['NET', W], ['HEARTH', C], ['TORCH', D], ['SMOKER', W], ['SONG', N], ['SPEECH', C], ['DRUMS', H]], ['HOMO SAPIENS APPEARED IN AFRICA.', 'FIRE, LANGUAGE AND ART SPREAD.']],
        ['FIRST CITIES', '10 KYA', 'GRAIN', D, [120, 170, 230], [250, 220, 160], [230, 190, 90], ['CROP', 'BUILD', 'LAW'], ['FARMS', 'POTTERY', 'VILLAGES', 'BRONZE', 'WRITING', 'TEMPLES'], [['WHEAT', D], ['RICE', W], ['MAIZE', H], ['MUD BRICK', D], ['STONE', C], ['TIMBER', W], ['KINGS', N], ['COUNCIL', W], ['PRIESTS', H]], ['FARMING LED TO VILLAGES AND CITIES.', 'WRITING AND THE WHEEL CHANGED ALL.']],
        ['INDUSTRY', '1760', 'COAL', H, [70, 70, 80], [160, 140, 120], [200, 120, 70], ['POWER', 'ROADS', 'TRADE'], ['STEAM ENGINES', 'RAILWAYS', 'FACTORIES', 'TELEGRAPH', 'ELECTRICITY', 'ASSEMBLY LINES'], [['COAL', H], ['HYDRO', W], ['OIL', D], ['RAIL', N], ['CANALS', W], ['STREETS', D], ['GUILDS', N], ['BANKS', H], ['SHIPS', W]], ['STEAM POWER TRANSFORMED WORK.', 'ELECTRIC LIGHT BROKE THE NIGHT.']],
        ['DIGITAL AGE', '1970', 'DATA', D, [10, 20, 50], [40, 90, 150], [90, 230, 255], ['CHIPS', 'NETWORK', 'MIND'], ['TRANSISTORS', 'PERSONAL PCS', 'INTERNET', 'MOBILE PHONES', 'CLOUD', 'NEURAL NETS'], [['SILICON', D], ['OPTICAL', C], ['QUANTUM', H], ['FIBER', W], ['RADIO', D], ['SATELLITE', C], ['OPEN', W], ['CLOSED', D], ['SHARED', H]], ['COMPUTERS AND THE WEB LINKED US.', 'MACHINES BEGAN TO LEARN.']],
        ['SINGULARITY', '2100', 'COMPUTE', H, [4, 0, 20], [90, 30, 140], [255, 120, 255], ['MIND', 'BODY', 'COSMOS'], ['SELF IMPROVING', 'BRAIN LINKS', 'DYSON SWARM', 'MATTER ASSEMBLY', 'SIM UNIVERSES', 'ENTROPY CONTROL'], [['MERGED', H], ['MANY', W], ['ONE', C], ['SYNTHETIC', D], ['LIGHT', H], ['NONE', N], ['STARS', H], ['VOID', C], ['BRANES', W]], ['INTELLIGENCE MAY OUTGROW ITS MAKERS.', 'THE UNIVERSE MAY END IN HEAT DEATH.']]
    ];
    G.ENDINGS = ['DIM SPARK', 'PATIENT GARDENER', 'WISE KEEPER', 'COSMIC ARCHITECT'];
    const COST = [.02, .05, .1, .18, .3, .5], RATE = [1, 2, 4, 7, 12, 20];
    G.goal = s => { const g = 100 * Math.pow(4.2, s), p = Math.pow(10, Math.floor(Math.log10(g)) - 1); return Math.round(g / p) * p; };
    G.stageData = (s, cfg = {}) => { const goal = G.goal(s), pace = Math.max(1, Math.min(1000, Math.round(+(cfg.pace == null ? 25 : cfg.pace) || 25))), R = goal / pace, sum = RATE.reduce((a, b) => a + b, 0); return { goal, click: Math.max(1, Math.round(goal / 500)), ups: COST.map((c, k) => ({ cost: Math.max(5, Math.round(goal * c)), auto: Math.max(1, Math.round(R * RATE[k] / sum)) })) }; };
    /* the whole game as editable data: the built-in tables with the project's overrides (P.godsim.data, sparse) laid over them. Everything the ROM shows or paces comes out of here. */
    G.resolve = P => {
        const cfg = (P && P.godsim && P.godsim.cfg) || {}, ov = (P && P.godsim && P.godsim.data) || {}, S = G.STAGES, num = (v, d, lo, hi) => (v == null || v === '' || isNaN(+v)) ? d : Math.max(lo, Math.min(hi, Math.round(+v)));
        const col = (v, d) => Array.isArray(v) && v.length === 3 ? v.map(c => Math.max(0, Math.min(255, Math.round(+c || 0)))) : d;
        const stages = S.map((st, i) => { const o = (ov.stages || [])[i] || {}, d = G.stageData(i, cfg), ud = o.ups || [], td = o.traits || [], fd = o.facts || [], sl = o.slots || [];
            return { name: up(o.name != null ? o.name : st[0], 19), era: up(o.era != null ? o.era : st[1], 14), resource: up(o.resource != null ? o.resource : st[2], 12), env: o.env == null ? st[3] : (+o.env === 255 ? N : num(o.env, st[3], 0, 3)),
                skyA: col(o.skyA, st[4]), skyB: col(o.skyB, st[5]), accent: col(o.accent, st[6]), slots: st[7].map((n, k) => up(sl[k] != null ? sl[k] : n, 10)),
                goal: num(o.goal, d.goal, 10, 2000000000), click: num(o.click, d.click, 1, 100000000),
                ups: st[8].map((n, k) => { const u = ud[k] || {}; return { name: up(u.name != null ? u.name : n, 16), cost: num(u.cost, d.ups[k].cost, 1, 2000000000), auto: num(u.auto, d.ups[k].auto, 1, 100000000) }; }),
                traits: st[9].map((t, k) => { const u = td[k] || {}; return { name: up(u.name != null ? u.name : t[0], 12), env: u.env == null ? t[1] : (+u.env === 255 ? N : num(u.env, t[1], 0, 3)) }; }),
                facts: st[10].map((f, k) => String(fd[k] != null ? fd[k] : f).slice(0, 39)) }; });
        const base = LD.build(cfg.seed || 7).npcs.map(n => up(String(n.n).split(' ')[0], 13)).filter((n, i, a) => n && a.indexOf(n) === i).slice(0, 12); while (base.length < 12) base.push('FRIEND ' + base.length);
        return { title: up(cfg.title || 'Cosmos Keeper', 31), stages, people: base.map((n, i) => up((ov.people || [])[i] != null ? ov.people[i] : n, 13)), endings: G.ENDINGS.map((n, i) => up((ov.endings || [])[i] != null ? ov.endings[i] : n, 23)) };
    };
    G.build = P => {
        const R = G.resolve(P), S = R.stages, people = R.people;
        const size = 48 + S.length * 92 + S.length * 6 * 24 + S.length * 9 * 16 + S.length * 2 * 40 + 12 * 14 + 4 * 24, b = new Uint8Array(size), dv = new DataView(b.buffer); let o = 0;
        const u8 = v => { b[o++] = v & 255; }, u16 = v => { dv.setUint16(o, v & 0xffff, true); o += 2; }, u32 = v => { dv.setUint32(o, v >>> 0, true); o += 4; }, str = (s, n) => { for (let i = 0; i < n; i++) u8(i < s.length ? s.charCodeAt(i) : 0); };
        u8(S.length); u8(6); u8(9); u8(12); u8(2); u8(3); u8(0); u8(0); str(R.title, 32); while (o < 48) u8(0);
        S.forEach((s, i) => { str(s.name, 20); str(s.era, 14); str(s.resource, 12); for (const n of s.slots) str(n, 10); u32(s.goal); u32(s.click); u16(rgb15(s.skyA)); u16(rgb15(s.skyB)); u16(rgb15(s.accent)); u8(s.env); u8(i); });
        S.forEach(s => s.ups.forEach(u => { str(u.name, 16); u32(u.cost); u32(u.auto); }));
        S.forEach(s => s.traits.forEach(t => { str(t.name, 12); u8(10); u8(t.env); u16(0); }));
        S.forEach(s => s.facts.forEach(f => str(f, 40))); for (const n of people) str(n, 14); for (const e of R.endings) str(e, 24);
        if (o !== size) throw new Error('size ' + o + ' vs ' + size);
        const hdr = 20 + 12, off = (hdr + 15) & ~15, blk = new Uint8Array((off + size + 15) & ~15), v = new DataView(blk.buffer);
        blk.set([...'NRGDATA1'].map(c => c.charCodeAt(0)), 0); v.setUint32(12, blk.length, true); v.setUint32(16, 1, true); blk.set([...'GSDT'].map(c => c.charCodeAt(0)), 20); v.setUint32(24, off, true); v.setUint32(28, size, true); blk.set(b, off);
        return { block: blk, warnings: [], stats: { stages: S.length, upgrades: S.length * 6, traits: S.length * 9, people: 12, bytes: size } };
    };
    /* pacing check: a player who taps twice a second and always buys the cheapest affordable upgrade; returns seconds per stage */
    G.simulate = (cfg = {}, P) => { const out = [], RS = P ? G.resolve(P).stages : null; for (let s = 0; s < G.STAGES.length; s++) { const d0 = G.stageData(s, cfg), d = RS ? { goal: RS[s].goal, click: RS[s].click, ups: RS[s].ups } : d0, n = d.ups.map(() => 0), free = Math.round(d.goal / 2000); let res = 0, t = 0; while (res < d.goal && t < 5000) { t++; const rate = free + d.ups.reduce((a, u, k) => a + u.auto * n[k], 0), mult = 1.35; res += (rate + 2 * d.click) * mult; for (let k = 0; k < 6; k++) { const c = d.ups[k].cost * Math.pow(1.18, n[k]); if (res >= c && c < d.goal * .9) { res -= c; n[k]++; } } } out.push(t); } return out; };
    if (node) module.exports = G; else root.NRGodSim = G;
})(typeof window !== 'undefined' ? window : globalThis);
