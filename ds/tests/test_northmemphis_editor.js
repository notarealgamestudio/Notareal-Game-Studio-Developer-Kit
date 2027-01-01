/* test_northmemphis_editor.js - the updated North Memphis editor data and pack round-trip.
 * The shipped DS game content: 7 districts, 8 masters/tapes, 8 beats, loop/FEAR prices, 5 venues,
 * burn/keep ending, and a win-path test that checks every master and the final night are reachable. */
'use strict';
const path = require('path');
const fs = require('fs');
process.chdir(path.join(__dirname, '..', 'tools'));
const H = require('../kit/nrnorthmemphis.js');
const W3 = require('../kit/nrworld3d.js');
let pass = 0, fail = 0;
const ok = (c, m) => { if (c) pass++; else { fail++; console.log('FAIL ' + m); } };

const C = H.defaults();
const names = C.districts.map(d => d.name);
ok(C.districts.length === 7, 'the editor ships 7 North Memphis districts');
ok(['SMOKEY CITY', 'FRAYSER', 'RALEIGH', 'HYDE PARK'].every(n => names.includes(n)), 'the four original districts are present');
ok(C.districts.some(d => /WHITEHAVEN/.test(d.name) && /FOUR CORNERS/.test(d.name)) && C.districts.some(d => /RIVERSIDE/.test(d.name)) && C.districts.some(d => /PYRAMID/.test(d.name)), 'Whitehaven Four Corners, Riverside Warehouses and The Pyramid are modelled');
ok(C.districts.every(d => d.landmark && d.spawn && Array.isArray(d.links) && d.links.length), 'every district has a landmark, spawn and road links');
ok(C.districts.find(d => d.id === 'smokey').links.length === 3 && C.districts.find(d => d.id === 'riverside').links.includes('pyramid') && C.districts.find(d => d.id === 'riverside').links.includes('whitehaven'), 'road links describe the connected tree map');

ok(C.masters.length === 8 && C.beats.length === 8, 'the game ships 8 masters and 8 master beats');
ok(C.masters.map(m => m.producer).join('|') === 'THE MANIAC|RAMSEY|PSYCHO|TEN|LIL GRIMM|HOH|TINI|N.O.D.', 'the real 8 producer-masters are present');
ok(C.masters.every(m => m.tape && m.short && C.districts.some(d => d.id === m.district)), 'every master has a tape, short name and existing district');
ok(C.masters.find(m => m.id === 'ten').district === 'whitehaven' && C.masters.find(m => m.id === 'tini').district === 'pyramid', 'TEN is in Whitehaven and TINI is at the Pyramid');
ok(C.beats.every(b => C.masters.some(m => m.id === b.master) && b.bpm >= 40 && b.bpm <= 240 && b.kit >= 0 && b.kit < H.KIT_NAMES.length && b.tape >= 0 && b.tape < H.TAPE_NAMES.length && b.chain.length >= 1 && b.chain.length <= 16), 'every beat has a master, BPM, kit, tape and valid chain');
ok(C.beats.find(b => b.master === 'maniac').bpm === 146 && C.beats.find(b => b.master === 'grimm').bpm === 158 && C.beats.find(b => b.master === 'hoh').tape === 1, 'the shipped beat settings match the studio data');

ok(C.loop.plainPrice === 15 && C.loop.cursedBase === 15 && C.loop.fearThresholds.join(',') === '2,4,7,10,14' && C.loop.fearPricePct.join(',') === '100,125,150,200,250,300', 'the loop and FEAR price table are the shipped values');
ok(C.loop.gearPrices.length === H.GEAR_NAMES.length && C.loop.sampleKinds.includes('PYRAMID'), 'gear prices and the Pyramid sample are editable data');
ok(C.venues.length === 5 && C.venues.map(v => v.name).sort().join('|') === ['CRYSTAL PALACE', 'DICE HOUSE', 'JUKE JOINT', 'POKER ROOM', 'THE PALOMINO'].sort().join('|'), 'the five venues/clubs are present');
ok(C.venues.find(v => v.id === 'crystal').room === 30 && C.venues.find(v => v.id === 'palomino').room === 13 && C.venues.find(v => v.id === 'dice').kind === 'back room' && C.venues.find(v => v.id === 'dice').game === 0 && C.venues.find(v => v.id === 'poker').game === 1, 'venues carry their room/game ids and door positions');
ok(C.ending.finalDistrict === 'riverside' && C.ending.venue === 'RIVERSIDE WAREHOUSE' && C.ending.requiredMasters === 8, 'the final night is at Riverside Warehouse after 8 masters');
ok(C.ending.burn.title === 'THE TRUTH' && C.ending.burn.fear === 0 && C.ending.burn.pricePct === 100 && C.ending.keep.fear === 5 && C.ending.keep.pricePct === 300, 'burn and keep endings have their street, FEAR and price changes');
ok(H.validate(C).errors.length === 0 && H.validate(C).warnings.length === 0, 'the shipped content validates with no errors or warnings');

/* win path */
const win = H.simulateRelease(C);
ok(win.ok && win.state.masters.length === 8 && win.state.beats.length === 8, 'the release win path reaches all 8 masters and all 8 beats');
ok(win.order.slice().sort().join('|') === C.masters.map(m => m.id).sort().join('|'), 'the win path covers every master id');
ok(win.state.ending && win.state.burn && win.state.keep && win.steps.some(s => s.what === 'final' && s.venue === 'RIVERSIDE WAREHOUSE'), 'the final night and both burn/keep endings are reachable');
ok(win.steps.filter(s => s.what === 'master').length === 8 && win.steps.filter(s => s.what === 'ending').length === 2, 'the route records 8 master steps and 2 ending steps');

/* editable content and honest failures */
const P = {};
let c1 = H.set(P, C);
c1.districts.find(d => d.id === 'smokey').name = 'Smokey Block';
c1.masters[0].producer = 'THE MANIAC II';
c1.masters[0].tape = 'WORLD OF A PSYCHO 94 (REMASTER)';
c1.beats[0].bpm = 150;
c1.loop.fearPricePct[5] = 350;
c1.venues.find(v => v.id === 'juke').name = 'RALEIGH JUKE JOINT';
c1.ending.burn.about = 'Burn every master in the warehouse.';
H.set(P, c1);
const kept = H.content(P);
ok(kept.districts.find(d => d.id === 'smokey').name === 'Smokey Block' && kept.masters[0].producer === 'THE MANIAC II' && kept.beats[0].bpm === 150 && kept.venues.find(v => v.id === 'juke').name === 'RALEIGH JUKE JOINT' && kept.ending.burn.about.startsWith('Burn'), 'district, master, beat, venue and ending edits are kept on the project');
ok(kept.loop.fearPricePct[5] === 350 && H.validate(kept).errors.length === 0, 'editing the FEAR price table is kept and valid');
const lv = H.previewLevel(kept);
ok(lv.objs.filter(o => o.t === 'npc').length === 8 && lv.objectives.length === 8 && lv.objs.some(o => o.t === 'boss') && lv.objs.some(o => o.name === 'RALEIGH JUKE JOINT'), 'the 3D preview carries all 8 masters, venues, objectives and the final night');
const packed = H.pack(kept), round = H.unpackPack(JSON.stringify(packed));
ok(round.ok && round.data.masters[0].tape.includes('REMASTER') && round.data.districts.length === 7, 'a North Memphis pack exports and reloads with edits');
const P2 = {};
const applied = H.applyPack(P2, packed);
ok(applied.ok && H.content(P2).venues.find(v => v.id === 'juke').name === 'RALEIGH JUKE JOINT', 'applying a pack sets the project content');
ok(!H.unpackPack({ format: 'wrong' }).ok && !H.unpackPack('{bad json').ok && !H.unpackPack({ format: H.PACK_FORMAT, version: 99, data: {} }).ok, 'bad packs are refused with a reason');

const noRiver = H.fix(C); noRiver.districts = noRiver.districts.filter(d => d.id !== 'riverside'); noRiver.districts.forEach(d => { d.links = d.links.filter(l => l !== 'riverside'); });
const dead = H.simulateRelease(noRiver);
ok(!dead.ok && dead.stuck.some(s => /TEN/.test(s.name) || /final/.test(s.what)), 'removing Riverside breaks the route and the test says which district/master is blocked');
const seven = H.fix(C); seven.masters.pop(); seven.beats.pop();
ok(!H.simulateRelease(seven).ok && H.validate(seven).warnings.some(w => /needs 8/.test(w)), 'removing a master or beat fails the 8-master win path with a reason');
const badLoop = H.fix(C); badLoop.loop.fearThresholds = [5, 3, 7, 10, 14];
ok(H.validate(badLoop).errors.some(e => /FEAR sale thresholds/.test(e)), 'out-of-order FEAR thresholds are reported as an error');
const badVen = H.fix(C); badVen.venues = [];
ok(H.validate(badVen).warnings.some(w => /No live club/.test(w)) && H.validate(badVen).warnings.some(w => /No back room/.test(w)), 'removing every venue reports that clubs and back rooms are missing');
const badJson = H.fix({}); badJson.masters = []; badJson.beats = [];
ok(!H.simulateRelease(badJson).ok && H.validate(badJson).errors.length === 0, 'empty master list fails the win path cleanly without crashing');

/* pack build into the prebuilt world3d engine (same path as the editor preview button) */
const built = W3.build({ arcade: { mode: 'sandbox3d', cfg: { title: 'North Memphis Preview' } }, level3d: lv, genre: 'platformer_3d' });
ok(built && built.block && built.stats.boxes > 10 && built.stats.entities >= 10 && built.block[0] === 78, 'the preview level packs into the world3d DS block');

/* editor panel text and file syntax */
const src = fs.readFileSync(path.join(__dirname, '..', 'editor', 'editor_games3d.js'), 'utf8');
ok(!/THE EIGHTH PRESSING/.test(src) && /Whitehaven Four Corners/.test(src) && /Riverside Warehouses/.test(src) && /burn-or-keep final night/.test(src), 'the panel describes the current seven-district game, not the old Eighth Pressing text');
ok(/NRNorthMemphis\.pack\(C\)/.test(src) && /NRNorthMemphis\.applyPack\(P/.test(src) && /NRNorthMemphis\.simulateRelease\(C\)/.test(src), 'the panel wires export, import and the 8-master win-path test');

console.log(`northmemphis editor: ${pass} passed, ${fail} failed`);
process.exit(fail ? 1 : 0);
