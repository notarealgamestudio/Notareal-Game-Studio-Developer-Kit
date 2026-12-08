/* nrbmac.js - the Dev Kit's data writer for BMAC GOES TO WAR (N64). Guns, enemy kinds and mission enemy counts become three sections of the
 * ROM's "NRGDATA1" block (BMWP, BMEN, BMMS); engine/bmac64/source/bm_block.h reads them over the built-in tables at start-up.
 * Fields and limits mirror bm_block.h exactly; tests/test_bmac.js builds a block here and has the real C reader apply it. */
(function (root) {
    'use strict';
    /*DEFAULTS*/
    const DEFAULTS = {"weapons":[{"name":"FISTS","dmg":0,"rate":0,"mag":0,"reserve":0,"spread":0,"pellets":1,"range":0,"reload":0,"burst":0,"splash":0,"splashr":0},{"name":"MA5B AR","dmg":1.8,"rate":4,"mag":60,"reserve":240,"spread":0.045,"pellets":1,"range":40,"reload":95,"burst":0,"splash":0,"splashr":0},{"name":"BR55 BATTLE","dmg":3.2,"rate":7,"mag":36,"reserve":144,"spread":0.01,"pellets":1,"range":55,"reload":85,"burst":3,"splash":0,"splashr":0},{"name":"M6D MAGNUM","dmg":6.5,"rate":22,"mag":12,"reserve":72,"spread":0.012,"pellets":1,"range":45,"reload":65,"burst":0,"splash":0,"splashr":0},{"name":"M90 SHOTGUN","dmg":1.5,"rate":40,"mag":8,"reserve":40,"spread":0.17,"pellets":8,"range":16,"reload":110,"burst":0,"splash":0,"splashr":0},{"name":"SRS99 SNIPER","dmg":21,"rate":70,"mag":4,"reserve":28,"spread":0.001,"pellets":1,"range":90,"reload":120,"burst":0,"splash":0,"splashr":0},{"name":"M41 SPNKR","dmg":24,"rate":60,"mag":2,"reserve":8,"spread":0.01,"pellets":1,"range":70,"reload":150,"burst":0,"splash":26,"splashr":5.2},{"name":"M7 SMG","dmg":1.1,"rate":3,"mag":60,"reserve":240,"spread":0.09,"pellets":1,"range":22,"reload":80,"burst":0,"splash":0,"splashr":0},{"name":"NEEDLER","dmg":1.6,"rate":7,"mag":24,"reserve":96,"spread":0.05,"pellets":1,"range":32,"reload":100,"burst":0,"splash":9,"splashr":3},{"name":"PLASMA RIFLE","dmg":2.2,"rate":8,"mag":100,"reserve":0,"spread":0.03,"pellets":1,"range":30,"reload":0,"burst":0,"splash":3.5,"splashr":1.8},{"name":"ENERGY SWORD","dmg":0,"rate":0,"mag":0,"reserve":0,"spread":0,"pellets":1,"range":0,"reload":0,"burst":0,"splash":0,"splashr":0}],"etypes":[{"name":"SOLDIER","hp":4,"speed":0.04,"range":16,"rate":30,"dmg":5,"pellets":1,"acc":0.55,"scale":1,"shield":0,"block":0,"panic":0,"melee":0},{"name":"HEAVY","hp":9,"speed":0.026,"range":11,"rate":52,"dmg":4,"pellets":3,"acc":0.45,"scale":1.18,"shield":0,"block":0,"panic":0,"melee":0},{"name":"SNIPER","hp":3,"speed":0.02,"range":34,"rate":105,"dmg":22,"pellets":1,"acc":0.8,"scale":1,"shield":0,"block":0,"panic":0,"melee":0},{"name":"COL. KANE","hp":44,"speed":0.034,"range":20,"rate":22,"dmg":7,"pellets":1,"acc":0.6,"scale":1.12,"shield":0,"block":0,"panic":0,"melee":0},{"name":"SCAVENGER","hp":3,"speed":0.052,"range":14,"rate":38,"dmg":3,"pellets":1,"acc":0.5,"scale":0.82,"shield":0,"block":0,"panic":1,"melee":0},{"name":"VANGUARD","hp":12,"speed":0.044,"range":18,"rate":34,"dmg":6,"pellets":1,"acc":0.6,"scale":1.22,"shield":14,"block":0.3,"panic":0,"melee":0},{"name":"BERSERKER","hp":16,"speed":0.06,"range":3,"rate":60,"dmg":0,"pellets":1,"acc":0,"scale":1.28,"shield":0,"block":0.4,"panic":0,"melee":1}],"missions":[{"name":"CINDER ROW","soldiers":10,"heavies":0,"snipers":0,"scavs":2,"vangs":0,"bersks":0},{"name":"DARK SITE","soldiers":11,"heavies":3,"snipers":0,"scavs":3,"vangs":1,"bersks":0},{"name":"COMPANY STORE","soldiers":11,"heavies":3,"snipers":2,"scavs":3,"vangs":2,"bersks":1},{"name":"FORT KANE","soldiers":12,"heavies":4,"snipers":2,"scavs":3,"vangs":3,"bersks":2}]};
    /*END*/
    const B = {};
    B.DEFAULTS = DEFAULTS;
    B.LIMITS = { weapon: { dmg: [0, 99.99], rate: [0, 255], mag: [0, 250], reserve: [0, 999], spread: [0, 0.6], pellets: [1, 16], range: [0, 200], reload: [0, 255], burst: [0, 6], splash: [0, 200], splashr: [0, 12] },
                 etype: { hp: [1, 250], speed: [0.001, 0.12], range: [1, 90], rate: [4, 250], dmg: [0, 100], pellets: [1, 8], acc: [0, 1], scale: [0.5, 1.6], shield: [0, 250], block: [0, 0.9] },
                 mission: { soldiers: [0, 30], heavies: [0, 12], snipers: [0, 8], scavs: [0, 12], vangs: [0, 10], bersks: [0, 8] } };
    const clone = o => JSON.parse(JSON.stringify(o));
    const num = (v, lo, hi, d) => { v = Number(v); if (!isFinite(v)) v = d; return Math.min(hi, Math.max(lo, v)); };
    B.fix = p => {
        const out = clone(DEFAULTS), src = p && p.bmac ? p.bmac : p || {};
        ['weapons', 'etypes', 'missions'].forEach(k => (src[k] || []).forEach((r, i) => { if (!r || !out[k][i]) return; const lim = B.LIMITS[{ weapons: 'weapon', etypes: 'etype', missions: 'mission' }[k]];
            Object.keys(lim).forEach(f => { if (r[f] !== undefined) out[k][i][f] = num(r[f], lim[f][0], lim[f][1], out[k][i][f]); });
            if (k === 'etypes') { if (r.panic !== undefined) out[k][i].panic = r.panic ? 1 : 0; if (r.melee !== undefined) out[k][i].melee = r.melee ? 1 : 0; }
            if (typeof r.name === 'string' && r.name.trim() && k !== 'weapons') out[k][i].name = r.name.toUpperCase().slice(0, 12); }));
        return out;
    };
    const u16 = (a, o, v) => { v = Math.round(v); a[o] = v & 255; a[o + 1] = (v >> 8) & 255; };
    B.packWeapons = d => { const o = new Uint8Array(d.weapons.length * 16); d.weapons.forEach((w, i) => { const a = i * 16; u16(o, a, w.dmg * 100); o[a + 2] = w.rate; o[a + 3] = w.mag; u16(o, a + 4, w.reserve); u16(o, a + 6, w.spread * 1000); o[a + 8] = w.pellets; u16(o, a + 9, w.range * 10); o[a + 11] = w.reload; o[a + 12] = w.burst; u16(o, a + 13, w.splash * 10); o[a + 15] = Math.round(w.splashr * 10); }); return o; };
    B.packEtypes = d => { const o = new Uint8Array(d.etypes.length * 16); d.etypes.forEach((e, i) => { const a = i * 16; o[a] = e.hp; o[a + 1] = Math.round(e.speed * 1000); o[a + 2] = Math.round(e.range); o[a + 3] = e.rate; o[a + 4] = e.dmg; o[a + 5] = e.pellets; o[a + 6] = Math.round(e.acc * 100); o[a + 7] = Math.round(e.scale * 100); o[a + 8] = e.shield; o[a + 9] = Math.round(e.block * 100); o[a + 10] = e.panic ? 1 : 0; o[a + 11] = e.melee ? 1 : 0; }); return o; };
    B.packMissions = d => { const o = new Uint8Array(d.missions.length * 8); d.missions.forEach((m, i) => { const a = i * 8; o[a] = m.soldiers; o[a + 1] = m.heavies; o[a + 2] = m.snipers; o[a + 3] = m.scavs; o[a + 4] = m.vangs; o[a + 5] = m.bersks; }); return o; };
    /* the DS/N64 build block: an NRGDATA1 header, a table of 12-byte section entries, then the section bytes (16-aligned) */
    B.build = P => {
        const d = B.fix(P), secs = [['BMWP', B.packWeapons(d)], ['BMEN', B.packEtypes(d)], ['BMMS', B.packMissions(d)]];
        const hdr = 20 + secs.length * 12; let at = (hdr + 15) & ~15; const offs = secs.map(s => { const o = at; at = (at + s[1].length + 15) & ~15; return o; });
        const blk = new Uint8Array(at), v = new DataView(blk.buffer);
        blk.set([...'NRGDATA1'].map(c => c.charCodeAt(0)), 0); v.setUint32(12, blk.length, true); v.setUint32(16, secs.length, true);
        secs.forEach((s, i) => { blk.set([...s[0]].map(c => c.charCodeAt(0)), 20 + i * 12); v.setUint32(24 + i * 12, offs[i], true); v.setUint32(28 + i * 12, s[1].length, true); blk.set(s[1], offs[i]); });
        return { block: blk, data: d, stats: { weapons: d.weapons.length, etypes: d.etypes.length, missions: d.missions.length, bytes: blk.length } };
    };
    if (typeof module !== 'undefined') module.exports = B; else root.NRBmac = B;
})(typeof self !== 'undefined' ? self : this);
