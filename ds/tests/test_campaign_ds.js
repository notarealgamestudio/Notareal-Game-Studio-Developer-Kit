/* The Gradius campaign as the DS arcade engine will read it: CMP4 packed by NR.shmupCampaign,
 * and NR.buildDSArcade putting it in the data block instead of the single-stage SHMP record.
 * The C side of this (engine/arcade/source/pwr.c and main.c) is source-only; this test proves the bytes.
 */
const fs = require('fs'), path = require('path');
const NR = require('../kit/nrkit.js');
const A = require('../kit/nrgradius.js');
let ok = 0, bad = 0;
const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };
const C4 = NR.shmupCampaign(A.gradiusCampaign());
const dv = new DataView(C4.buffer, C4.byteOffset);
const stage = i => { const o = dv.getUint32(4 + i * 4, true); return { at: o, b: C4.subarray(o, o + 160) }; };
const u16 = (b, o) => b[o] | b[o + 1] << 8;

/* ---- header ---- */
t('CMP4 starts with a version and a stage count', C4[0] === 1 && C4[1] === 4);
t('power-ups are flagged on', (C4[2] & 1) === 1);
t('the size is header + four 160-byte stage records', C4.length === 4 + 4 * 4 + 4 * 160);
t('the stage offsets point at the records in order', [0, 1, 2, 3].every(i => dv.getUint32(4 + i * 4, true) === 20 + i * 160));

/* ---- each stage ---- */
const S = [0, 1, 2, 3].map(stage);
t('every stage record is SHMP-shaped', S.every(s => s.b[0] === 1 && s.b[1] >= 3 && s.b[2] >= 5));
t('boss hp climbs 24/32/40/48', S.map(s => s.b[3]).join(',') === '24,32,40,48');
t('stage 1 opens gently', S[0].b[1] === 3);
t('every stage has a capsule type and a special type', S.every(s => {
    const ty = s.b[1]; let common = 0, special = 0;
    for (let k = 0; k < ty; k++) { if (s.b[8 + k * 8 + 7] === 1) common++; if (s.b[8 + k * 8 + 7] === 2) special++; }
    return common === 1 && special === 1;
}));
t('the capsule is the same colour in every stage', new Set(S.map(s => { for (let k = 0; k < s.b[1]; k++) if (s.b[8 + k * 8 + 7] === 1) return s.b[8 + k * 8 + 5]; })).size === 1);
t('the capsule is magenta in the engine palette', (() => { const s = S[0]; for (let k = 0; k < s.b[1]; k++) if (s.b[8 + k * 8 + 7] === 1) return s.b[8 + k * 8 + 5] === 8; })());
t('the four special carriers have four different colours', new Set(S.map(s => { for (let k = 0; k < s.b[1]; k++) if (s.b[8 + k * 8 + 7] === 2) return s.b[8 + k * 8 + 5]; })).size === 4);
t('the special carrier colours are red, green, blue, gold', (() => {
    const want = [5, 6, 7, 1];
    return S.every((s, i) => { for (let k = 0; k < s.b[1]; k++) if (s.b[8 + k * 8 + 7] === 2) return s.b[8 + k * 8 + 5] === want[i]; });
})());
t('each stage names its exclusive power', S.map(s => s.b[6]).join(',') === '3,4,5,6');
t('the exclusives are all different', new Set(S.map(s => s.b[6])).size === 4);
t('a plain enemy carries nothing', S.every(s => { for (let k = 0; k < s.b[1]; k++) if (s.b[8 + k * 8 + 7] === 0) return true; return false; }));

/* ---- waves ---- */
t('waves are sorted and inside the record', S.every(s => { let last = -1; for (let k = 0; k < s.b[2]; k++) { const at = u16(s.b, 56 + k * 6); if (at < last) return false; last = at; } return true; }));
t('every wave points at a real type', S.every(s => { for (let k = 0; k < s.b[2]; k++) if (s.b[56 + k * 6 + 2] >= s.b[1]) return false; return true; }));
t('the campaign has the stage-1 capsule wave', (() => { const s = S[0]; for (let k = 0; k < s.b[2]; k++) if (s.b[56 + k * 6 + 2] === 1) return true; return false; })());

/* ---- refusals: a bad campaign never packs ---- */
const bad1 = { stages: [] }, bad2 = { stages: new Array(5).fill(A.GRADIUS.stages[0]) };
const bad3 = { stages: [{ types: [{ hp: 1, tint: '#ffffff' }], waves: [] }] };
const bad4 = { stages: [{ types: [{ hp: 1, tint: '#ffffff' }], waves: [{ at: 10, type: 0, n: 1, form: 0, x: 10 }] }] };
const bad5 = { stages: [{ types: [{ hp: 1, tint: '#ffffff', carrier: 'common' }], waves: [{ at: 10, type: 0, n: 1, form: 0, x: 10 }], special: 'laser' }] };
const throws = f => { try { f(); return false; } catch (e) { return true; } };
t('no stages is refused', throws(() => NR.shmupCampaign(bad1)));
t('five stages is refused', throws(() => NR.shmupCampaign(bad2)));
t('a stage with no waves is refused', throws(() => NR.shmupCampaign(bad3)));
t('a stage with no capsule carrier is refused', throws(() => NR.shmupCampaign(bad4)));
t('an unknown exclusive is refused', throws(() => NR.shmupCampaign(bad5)));
t('a non-list is refused', throws(() => NR.shmupCampaign({})));

/* ---- the DS data block ---- */
const P = { arcade: { mode: 'shmup', cfg: { campaign: A.gradiusCampaign() } }, songs: [] };
const built = NR.buildDSArcade(P, null);
const find = (blk, id) => { const d = new DataView(blk.buffer, blk.byteOffset), n = d.getUint32(16, true); for (let i = 0; i < n; i++) if (Buffer.from(blk.slice(20 + i * 12, 24 + i * 12)).toString() === id) return { off: d.getUint32(24 + i * 12, true), size: d.getUint32(28 + i * 12, true) }; return null; };
const cmp = find(built.block, 'CMP4'), shmp = find(built.block, 'SHMP');
t('the ROM block gets a CMP4 section', !!cmp && cmp.size === C4.length);
t('a campaign does not also pack a single-stage SHMP', !shmp);
t('the packed CMP4 is the campaign byte for byte', cmp && Buffer.compare(Buffer.from(built.block.slice(cmp.off, cmp.off + cmp.size)), Buffer.from(C4)) === 0);
t('the block still carries the arcade config', !!find(built.block, 'ARCF'));
const viaName = NR.buildDSArcade({ arcade: { mode: 'shmup', cfg: { campaign: 'gradius' } }, songs: [] }, null);
const vn = find(viaName.block, 'CMP4');
t('a project can ask for the campaign by name', !!vn && vn.size === C4.length && Buffer.compare(Buffer.from(viaName.block.slice(vn.off, vn.off + vn.size)), Buffer.from(C4)) === 0);
const single = NR.buildDSArcade({ arcade: { mode: 'shmup', cfg: { design: A.SHMUP_DESIGN ? A.SHMUP_DESIGN() : { types: [{ hp: 1 }], waves: [{ at: 1, type: 0, n: 1, form: 0, x: 10 }] } } } }, null);
t('a plain shmup still packs SHMP, not CMP4', !!find(single.block, 'SHMP') && !find(single.block, 'CMP4'));

/* ---- the engine-side contract is documented in one place ---- */
const h = fs.readFileSync(path.join(__dirname, '../engine/arcade/source/pwr.h'), 'utf8');
t('pwr.h has the same power order as the packer', /PW_SPEED, PW_RAPID, PW_SHIELD, PW_OPTION, PW_MISSILE, PW_SPREAD, PW_NOVA/.test(h));
t('the packer ids match the C enum', NR.GRADIUS_POWER_ID.option === 3 && NR.GRADIUS_POWER_ID.nova === 6);

/* ---- the DS engine side is wired (source only, but it has to be there and use the same offsets) ---- */
const mainC = fs.readFileSync(path.join(__dirname, '../engine/arcade/source/main.c'), 'utf8');
const pwrC = fs.readFileSync(path.join(__dirname, '../engine/arcade/source/pwr.c'), 'utf8');
t('main.c includes the power-up module', /#include "pwr\.h"/.test(mainC));
t('main.c reads the CMP4 campaign section', /sec\("CMP4"/.test(mainC));
t('main.c reads the carrier from type byte 7', /SHM\[8 \+ e->ty \* 8 \+ 7\]/.test(mainC));
t('main.c takes the exclusive from stage byte 6', /cmp_special = SHM\[6\]/.test(mainC));
t('main.c extends the colour table to the carrier colours', /t\[8\] = RGB\(255, 74, 210\)/.test(mainC) && /t\[5\] = RGB\(255, 74, 74\)/.test(mainC));
t('main.c drops from a kill, draws the drop and collects it', /pwr_spawn\(dr/.test(mainC) && /pwr_step\(dr/.test(mainC) && /pwr_collect\(dr/.test(mainC) && /carrier's drop/.test(mainC));
t('main.c uses every rack effect', ['PW_OPTION', 'PW_SPREAD', 'PW_MISSILE', 'PW_NOVA', 'PW_SHIELD', 'pwr_ship_speed', 'pwr_fire_interval'].every(k => mainC.includes(k)));
t('main.c advances stages and restarts only the current one', /shmup_clear_stage\(\)/.test(mainC) && /cmp_load\(cmp_stage\)/.test(mainC));
t('the DS build picks up pwr.c automatically (BlocksDS wildcard sources)', fs.existsSync(path.join(__dirname, '../engine/arcade/source/pwr.c')));
t('pwr.c gives a shield pickup two charges', /PW_SHIELD \? 2 : 1/.test(pwrC));

console.log(ok + ' passed, ' + bad + ' failed');
process.exit(bad ? 1 : 0);
