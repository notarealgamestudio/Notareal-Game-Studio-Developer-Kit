// Battle for Rhodesia: C Squadron - campaign data, validator, packer, template and ROM patch checks
const fs = require('fs'), R = require('../kit/nrrhodesia.js'), W3 = require('../kit/nrworld3d.js'), K = require('../kit/nrkit.js'), T = require('../kit/nrtemplates.js'), V = require('../kit/nrverify.js'), S = require('../kit/nrscope.js');
let pass = 0, fail = 0; const t = (n, c) => { c ? pass++ : (fail++, console.log('FAIL', n)); };
const D = R.defaults(), P = { rhodesia: D, arcade: { mode: 'rhodesia', cfg: { title: D.title } }, meta: { title: D.title }, genre: 'military_shooter', console: 'ds' };
t('campaign has five missions with the real operation names', D.missions.length === 5 && D.missions.map(m => m.code).join('|') === 'OP NEUTRON|OP SHOVEL|OP DINGO|OP GATLING|OP DICE');
t('missions cover recon, sabotage and raid types', new Set(D.missions.map(m => m.type)).size === 3);
t('every mission ends with extraction and has enemies', D.missions.every(m => m.objs[m.objs.length - 1].kind === 4 && m.ents.some(e => e.type <= 3)));
t('title fits the DS header (31 chars)', D.title.length <= 31);
t('defaults validate cleanly', R.validate(P).ok && R.validate(P).warnings.length === 0);
t('historical framing note is present', /unrecognised white-minority state/.test(D.note) && D.missions.every(m => m.note.length > 30 && m.note.length <= 119));
{ const B = JSON.parse(JSON.stringify(D)); B.missions[0].objs[1].hold = 0; t('validator catches an invalid hold', !R.validate({ rhodesia: B }).ok); }
{ const B = JSON.parse(JSON.stringify(D)); B.missions[0].boxes.push({ x0: -1, y0: 0, z0: 45, x1: 1, y1: 2, z1: 47, col: [1, 2, 3] }); t('validator catches a blocked spawn', R.validate({ rhodesia: B }).problems.some(p => /spawn/.test(p))); }
{ const B = JSON.parse(JSON.stringify(D)); B.missions[1].objs = B.missions[1].objs.filter(o => o.kind !== 4); t('validator requires an extraction objective', !R.validate({ rhodesia: B }).ok); }
t('W3DW section: mode 6 and 4 weapons / 4 enemy types', (() => { const b = R.packW3DW(D); return b.length === 80 + 4 * 24 + 4 * 16 && b[0] === 6 && b[6] === 4 && b[7] === 4; })());
t('RHOD section: version, mission count, sequential sizes', (() => { const r = R.packRHOD(D), dv = new DataView(r.buffer); t('RHOD head', r[0] === 1 && r[1] === 5); let o = 8, ok = true; for (let i = 0; i < 5; i++) { const nb = dv.getUint16(o + 14, true), ne = dv.getUint16(o + 16, true), no = dv.getUint16(o + 18, true); if (nb !== D.missions[i].boxes.length || ne !== D.missions[i].ents.length || no !== D.missions[i].objs.length) ok = false; o += 352 + nb * 24 + ne * 8 + no * 50; } return ok && o === r.length; })());
{ const b = W3.build(P), ids = []; for (let i = 0; i < 5; i++) ids.push(Buffer.from(b.block.slice(20 + i * 12, 24 + i * 12)).toString());
  t('world3d build makes NRGDATA1 with W3DW + RHOD + pre-rendered art sections', Buffer.from(b.block.slice(0, 8)).toString() === 'NRGDATA1' && ids.join(',') === 'W3DW,RHOD,RART,RSPR,RTEX' && b.block.length <= 512 * 1024); }
{ const tpl = new Uint8Array(fs.readFileSync(__dirname + '/../engine/world3d/nr_world3d.nds')), out = K.patchROM(tpl, W3.build(P).block), chk = V.rom(out.rom); t('patched DS ROM passes NRVerify', out.rom.length === tpl.length && chk.ok); }
t('pre-rendered art pack: 6 loading screens, PT 256x192 art', R.artCount() === 6 && R.ART_NAMES.length === 6 && R.TEX_NAMES.length === 7 && (() => { const p = R.artPreview(0); return p && p[0] === 80 && p[1] === 84 && p.length === 4 + 512 + 256 * 192; })());
t('RART / RSPR / RTEX sections hold their counts', (() => { const a = R.packRART(), s = R.packRSPR(), x = R.packRTEX(); return a[0] === 1 && a[1] === 6 && s[0] === 1 && s[1] === 5 && x[0] === 1 && x[1] === 7; })());
t('mission loading art and box textures pack into RHOD', (() => { const r = R.packRHOD(P.rhodesia), dv = new DataView(r.buffer); let o = 8, ok = true; for (let i = 0; i < 5; i++) { if (r[o + 5] !== P.rhodesia.missions[i].art) ok = false; o += 352; for (let b = 0; b < P.rhodesia.missions[i].boxes.length; b++) { if (r[o + 22] !== P.rhodesia.missions[i].boxes[b].tex) ok = false; o += 24; } o += P.rhodesia.missions[i].ents.length * 8 + P.rhodesia.missions[i].objs.length * 50; } return ok && o === r.length && P.rhodesia.missions.every(m => m.boxes.every(b => b.tex >= 0 && b.tex <= 6)); })());
{ const B = JSON.parse(JSON.stringify(D)); B.missions[0].art = 9; t('validator catches bad loading art', !R.validate({ rhodesia: B }).ok); }
{ const B = JSON.parse(JSON.stringify(D)); B.missions[0].boxes[0].tex = 9; t('validator catches bad box texture', !R.validate({ rhodesia: B }).ok); }
{ const base = JSON.parse(fs.readFileSync(__dirname + '/../examples/lakewood_run.json')), a = T.apply('battle_for_rhodesia', base, { console: 'ds' }), Q = a.project;
  t('template applies: campaign project, DS, rhodesia tab', a.tab === 'rhodesia' && a.engine === 'arcade' && Q.console === 'ds' && Q.arcade.mode === 'rhodesia' && Q.rhodesia.missions.length === 5 && Q.arcade.cfg.title === 'BATTLE FOR RHODESIA: C SQUADRON');
  t('template project is in the rhodesia workspace and keeps its data in tidy', S.engine(Q) === 'rhodesia' && S.show(Q, 'rhodesia') && !!(Q.rhodesia && Q.arcade && Q.rhodesia.missions));
  t('template is listed and finds the 3D campaign engine', T.get('battle_for_rhodesia').tab === 'rhodesia' && W3.MODES.rhodesia === 6); }
console.log(`rhodesia: ${pass} passed, ${fail} failed`); process.exit(fail ? 1 : 0);
