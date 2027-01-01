// DS 3D wrestling: the editor's roster becomes a WRCF block the engine reads.
global.window = global; const K = require('../kit/nrkit.js'); let f = 0; const ck = (c, m) => { console.log((c ? 'PASS ' : 'FAIL ') + m); if (!c) f++; };
const W = K.WRESTLE_DEFAULT(); W.matchType = 2; W.roster.push({ name: 'Lady Hex', sex: 1, skin: 5, hair: 3, hairc: 4, eyes: 2, beard: 0, top: 6, pants: 3, boots: 1, height: .95, build: .9, fin: 3, heel: 1, preset: 2, key: 7, tempo: 140 });
const r = K.buildDSWrestling({ wrestle: W }), b = r.block, dv = new DataView(b.buffer, b.byteOffset), off = dv.getUint32(24, true);
ck(String.fromCharCode(...b.slice(20, 24)) === 'WRCF', 'section id WRCF'); ck(b[off] === 3 && b[off + 1] === 2, 'count 3, match type 2');
ck(b[off + 2] === 1, 'rules byte: body-part damage on by default');
ck(K.buildDSWrestling({ wrestle: { ...W, limbs: false } }).block[off + 2] === 0, 'body-part damage can be turned off');
/* WTMG: match timings in frames, the TNA Impact: Cross the Line numbers by default; the engine reads them, no rebuild needed */
const tr = K.buildDSWrestling({ wrestle: { ...W, floorFrames: 200, topRopeFrames: 160, topRopeLand: 90, guardFrames: 30, reverseFrames: 12, hitWindow: 10 } }).block, tdv = new DataView(tr.buffer, tr.byteOffset), toff = tdv.getUint32(24 + 12, true);
ck(tdv.getUint32(16, true) === 3 && String.fromCharCode(...tr.slice(20 + 12, 24 + 12)) === 'WTMG' && tdv.getUint32(28 + 12, true) === 12, 'project timings are written as a 12-byte section WTMG (WRPR follows)');
ck(tr[toff] === 200 && tr[toff + 1] === 0 && tr[toff + 2] === 160 && tr[toff + 4] === 90, 'WTMG holds floor 200, top-rope 160, landing 90');
ck(tr[toff + 6] === 12 && tr[toff + 7] === 0 && tr[toff + 8] === 30 && tr[toff + 10] === 10, 'WTMG holds reversal 12, guard 30, hit window 10');
const tclamp = K.buildDSWrestling({ wrestle: { ...W, guardFrames: 10, reverseFrames: 24, hitWindow: 99 } }).block, tc = new DataView(tclamp.buffer, tclamp.byteOffset), tco = tc.getUint32(24 + 12, true);
ck(tclamp[tco + 6] === 9 && tclamp[tco + 8] === 10 && tclamp[tco + 10] === 24, 'reverse window stays below guard and windows clamp');
ck(K.buildDSWrestling({ wrestle: { ...W, floorFrames: undefined, topRopeFrames: undefined, topRopeLand: undefined, guardFrames: undefined, reverseFrames: undefined, hitWindow: undefined } }).block.length < tr.length, 'no WTMG when the project leaves the engine its defaults');
const emsrc = require('fs').readFileSync(__dirname + '/../engine/wrestling/source/match.c', 'utf8'), emmain = require('fs').readFileSync(__dirname + '/../engine/wrestling/source/main.c', 'utf8'), fsrc = require('fs').readFileSync(__dirname + '/../icw_source/source/match.c', 'utf8'), rsrc = require('fs').readFileSync(__dirname + '/../shared/wrestle_rules.h', 'utf8');
ck(/int wr_floor = 130/.test(emsrc) && /"WTMG"/.test(emmain) && /n >= 12/.test(emmain) && /wr_rev/.test(emmain) && /wr_hitwin/.test(emmain), 'the engine source reads all six WTMG values and defaults to the TNA numbers');
ck(/wr_guard_held_dur/.test(emsrc) && /wr_guard_held_dur/.test(fsrc) && /wr_reversal\(d->t, wr_rev\)/.test(emsrc) && /wr_reversal\(d->t, wr_rev\)/.test(fsrc) && /wr_in_hitwin/.test(rsrc), 'both match engines share hold-guard, timed reversal and hit-window rules');
ck(/INCOMING: TAP L TO REVERSE/.test(fsrc) && /MASH A \+ B: KICK OUT/.test(fsrc) && /COUNTERS %d  BIG FINISH/.test(fsrc) && /crit_rev/.test(fsrc), 'the full game has defensive coach hints and counts counters in the report');
ck(/reverse_lock\(s, o\)/.test(emsrc) && /reverse_lock\(a, d\)/.test(emsrc), 'the studio engine lets player and CPU counter a lockup');
const rec = off + 4 + 80; ck(String.fromCharCode(...b.slice(rec, rec + 8)) === 'LADY HEX', 'name upper-cased'); ck(b[rec + 16] === 1 && b[rec + 17] === 5 && b[rec + 27] === 3 && b[rec + 28] === 1, 'look, finisher and heel bytes');
ck(b[rec + 25] === 95 && b[rec + 26] === 90, 'height and build x100');
ck(b[off + 4 + 32] === 100 && b[off + 4 + 40 + 33] === 110, 'stat bytes (power/toughness)');
let threw = false; try { K.buildDSWrestling({ wrestle: { roster: [W.roster[0]] } }); } catch (e) { threw = true; } ck(threw, 'one wrestler is refused');
const fs = require('fs'), rom = fs.readFileSync(__dirname + '/../engine/wrestling/nr_wrestling.nds'); const p = K.patchROM(new Uint8Array(rom), b); ck(p.rom.length === rom.length, 'patches the wrestling ROM');

/* twelve wrestlers: the roster the DS select screen lays out 6 x 2 */
const mk = n => Array.from({ length: n }, (_, i) => Object.assign({}, W.roster[0], { name: 'W' + (i + 1) }));
const r12 = K.buildDSWrestling({ wrestle: { roster: mk(12) } }).block, o12 = new DataView(r12.buffer, r12.byteOffset).getUint32(24, true);
ck(K.WRESTLE_MAX === 12 && r12[o12] === 12, 'twelve wrestlers fit the roster (engine SLOT[12])');
ck(String.fromCharCode(...r12.slice(o12 + 4 + 11 * 40, o12 + 4 + 11 * 40 + 3)) === 'W12', 'the twelfth record is written');
ck(K.buildDSWrestling({ wrestle: { roster: mk(14) } }).block[o12] === 12, 'a longer cast is cut at twelve, not thirteen');
const both = mk(12).map(w => Object.assign({}, w, { faceWrap: { b64: Buffer.from(new Uint8Array(8192)).toString('base64') }, portraitWrap: { b64: Buffer.from(new Uint8Array(4232)).toString('base64') } }));
const rb = K.buildDSWrestling({ wrestle: { roster: both } });
ck(new DataView(rb.block.buffer).getUint32(16, true) === 3 && rb.block.length < 256 * 1024, 'twelve faces and twelve menu pictures fit the 256 KB block');
ck(K.patchROM(new Uint8Array(rom), rb.block).rom.length === rom.length, 'the full twelve-wrestler block patches the ROM');
const esrc = fs.readFileSync(__dirname + '/../engine/wrestling/source/main.c', 'utf8'), csrc = fs.readFileSync(__dirname + '/../engine/wrestling/source/cast.c', 'utf8'), hsrc = fs.readFileSync(__dirname + '/../engine/wrestling/source/nrg.h', 'utf8');
ck(/SLOT\[12\]/.test(esrc) && /roster\[12\]/.test(esrc) && /face_ov\[12\]/.test(esrc) && /c > 12/.test(esrc), 'the engine source holds twelve roster slots');
ck(/#define POR_N 12/.test(csrc) && /256 \* 1024/.test(hsrc), 'the engine keeps twelve menu pictures in a 256 KB block');
const icsrc = fs.readFileSync(__dirname + '/../engine/wrestling/source/icw.h', 'utf8');
ck(/C_ROOKIE, C_COUNT/.test(icsrc) && /C_THIEF, C_ROOKIE \}/.test(esrc), 'the twelfth slot is a Rookie with its own cast id');
ck(/blank_head\[64 \* 64\], blank_por\[46 \* 46\]/.test(csrc) && /make_blank\(\)/.test(csrc), 'the placeholder head and tile are real art, not a null texture');
ck(/if \(id == C_THIEF\) l->faceTex/.test(csrc) && /else l->faceTex = load_tex_pal\(blank_head/.test(csrc), 'a wrestler with no picture gets a blank head, never the Thief\'s');
ck(/id == C_ROOKIE && !face/.test(csrc), 'the Rookie slot stays blank until the art pack fills it');
ck(/cast_set_face\(SLOT\[k\], face_ov\[k\]\)/.test(esrc) && /ov_face_has\[id\]/.test(csrc) && /cast_set_face/.test(icsrc), 'an art-pack face wrap reaches the stock cast when the ROM has no WRCF record');

/* WP-7.216: TV presentation - WRPR switches, pause move list, status strip, crowd audio, card, replay */
const wrprOf = blk => { const dv2 = new DataView(blk.buffer, blk.byteOffset), n = dv2.getUint32(16, true); for (let i = 0; i < n; i++) if (String.fromCharCode(...blk.slice(20 + i * 12, 24 + i * 12)) === 'WRPR') { const o = dv2.getUint32(24 + i * 12, true); return { o, size: dv2.getUint32(28 + i * 12, true), v: blk[o] }; } return null; };
const wd = wrprOf(K.buildDSWrestling({ wrestle: W }).block);
ck(wd && wd.size === 1 && wd.v === 31, 'WRPR is written with all five presentation switches on by default');
ck(wrprOf(K.buildDSWrestling({ wrestle: { ...W, tvCard: false, tvAnnouncer: false, tvChants: false } }).block).v === 0b01100, 'WRPR bits 0, 1 and 4 turn off with the editor checkboxes');
ck(/tvCard/.test(require('fs').readFileSync(__dirname + '/../editor/editor_fight.js', 'utf8')) && /tvChants/.test(require('fs').readFileSync(__dirname + '/../editor/editor_fight.js', 'utf8')), 'the editor exposes the presentation checkboxes');
ck(/load_presentation/.test(emmain) && /"WRPR"/.test(emmain) && /tv_card = p & 1/.test(emmain), 'the studio engine reads the WRPR switches');
ck(!/move_hint/.test(fsrc) && !/move_hint/.test(emsrc), 'no permanent move-hint box in either match engine');
ck(/MOVE LIST/.test(fsrc) && /MOVE LIST/.test(emsrc) && /STATUS/.test(fsrc) && /STATUS/.test(emsrc) && /OPTIONS/.test(fsrc) && /OPTIONS/.test(emsrc), 'both pause menus have the move list, status and options pages');
ck(/KICK OUT!  PRESS A OR TAP SCREEN/.test(fsrc) && /KICK OUT!  PRESS A OR TAP SCREEN/.test(emsrc) && /ESCAPE!  PRESS A OR TAP SCREEN/.test(fsrc) && !/COUNTER NOW|GUARD UP|LOCK UP \(B\) THEN B/.test(fsrc) && !/COUNTER NOW|GUARD UP|LOCK UP \(B\) THEN B/.test(emsrc), 'the bottom box shows only the tap bar for pins, holds and the count, with no button hints');
ck(/KEY_A \| KEY_B \| KEY_TOUCH/.test(emsrc) && /KEY_TOUCH/.test(fsrc), 'A, B and the touchscreen all count for mashing out of a pin or a hold');
ck(/crowd_audio_tick/.test(require('fs').readFileSync(__dirname + '/../shared/crowd_audio.h', 'utf8')) && /crowd_boo/.test(emsrc) && /crowd_cheer/.test(emsrc) && /crowd_gasp/.test(emsrc) && /crowd_chant\(0\)/.test(emsrc) && /crowd_chant\(1\)/.test(emsrc) && /announcer_say/.test(emsrc), 'crowd cheers, boos, gasps, both chants and the announcer are wired in the studio engine');
ck(!/THIS IS AWESOME|HEY HEY GOODBYE|clap, clap/.test(fsrc) && !/THIS IS AWESOME|HEY HEY GOODBYE|clap, clap/.test(emsrc), 'the chants play as crowd audio only, never as caption text');
ck(/prematch_card\(player, opp\)/.test(emsrc) && /run_finisher_replay/.test(emsrc), 'the studio engine has the prematch card and the finisher replay');
process.exit(f ? 1 : 0);
