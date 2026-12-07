#!/usr/bin/env node
/* Regression test for the Richmond 64 data writer: encode, parse, wrap, rules, story, editing and size limits. */
const C = require('../kit/nrrichmond64.js');
const assert = require('assert');
let n = 0;
const ok = (v, msg) => { assert.ok(v, msg); n++; };

ok(C.DISTRICTS.length === 6 && C.WEAPONS.length === 4 && C.TYPES.length === 3 && C.JOBS.length === 6, 'default counts');
ok(C.JOBS.filter(j => j.type === 1).length === 1 && C.JOB_KINDS.length === 2, 'one shakedown run in the defaults');
ok(C.RULES.some(r => r.key === 'cop_n') && C.RULES.some(r => r.key === 'heat_start'), 'police rules are editable options');
ok(C.CAST.length === 11 && C.YOU.name === 'STEVE', 'a cast of the studio characters and a named driver');
ok(C.JOBS.every(j => j.contact < C.CAST.length), 'every run names a contact from the cast');
ok(C.STORY.station && C.STORY.tracks.length === 6 && C.STORY.tracks.every(t => t.length <= 39), 'the car radio has a station and tracks');
ok(C.RULES.some(r => r.key === 'ped_n') && C.RULES.some(r => r.key === 'star_heat'), 'the crowd and the wanted stars are editable options');
ok(C.RULES.some(r => r.key === 'ped_turn') && C.RULES.some(r => r.key === 'ped_gap') && C.RULES.some(r => r.key === 'ped_wait'), 'the crowd crossing and kerb behaviour are editable options');
ok(C.RULES.some(r => r.key === 'traffic_yield' && r.def === 16), 'the distance traffic gives way at is an editable option');
ok(C.DISTRICTS.every(d => d.name.length <= 15 && d.wall >= 0 && d.wall <= 0x7fff), 'district rows fit');
ok(C.RULES.length >= 25 && new Set(C.RULES.map(r => r.id)).size === C.RULES.length, 'rule ids are unique');
ok(C.RULES.every(r => r.def >= r.min && r.def <= r.max), 'rule defaults are inside their ranges');
{ const back = C.hex(C.pack('#ff8000')), v = parseInt(back.slice(1), 16);
  ok(Math.abs((v >> 16 & 255) - 255) <= 8 && Math.abs((v >> 8 & 255) - 128) <= 8 && (v & 255) <= 8, 'colour pack keeps the hue (' + back + ')');
  ok(C.hex(C.pack('#000000')) === '#000000' && C.hex(C.pack('#ffffff')) === '#ffffff', 'black and white round trip'); }

const built = C.build({});
ok(built.districts === 6 && built.jobs === 6, 'build counts');
ok(built.block.length < 65536, 'fits the 64 KB NRG slot');
ok(String.fromCharCode.apply(null, built.block.slice(0, 8)) === 'NRGDATA1', 'NRGDATA1 magic');
const dv = new DataView(built.block.buffer);
ok(dv.getUint32(8, true) === 65536, 'capacity 65536 for kit/nrkit.js patchROM');
ok(dv.getUint32(16, true) === 2, 'two sections (RG64, RGST)');
const off = dv.getUint32(20 + 4, true), size = dv.getUint32(20 + 8, true);
const G = C.parse(built.block.slice(off, off + size));
ok(G.districts.length === 6 && JSON.stringify(G.districts) === JSON.stringify(C.DISTRICTS), 'districts round trip');
ok(G.weapons.length === 4 && G.weapons[3].pellets === 7 && G.weapons[3].spread === 0.17, 'shotgun round trip');
ok(G.types[1].hp === 12 && G.types[1].scale === 1.2 && G.types[1].speed === 3.2, 'crew type round trip');
ok(G.jobs[4].seconds === 270 && G.jobs[4].enemies === 12, 'last job round trip');
ok(G.jobs[5].type === 1 && G.jobs[0].type === 0 && G.jobs[5].name === 'SHAKEDOWN', 'run type round trip');
ok(G.police.body === C.POLICE.body && G.police.stripe === C.POLICE.stripe && G.police.light === C.POLICE.light, 'patrol paint round trip');
ok(G.cast.length === C.CAST.length && G.cast[0].name === 'AUSTIN' && G.cast[0].role === 0 && G.cast[0].line === C.CAST[0].line, 'cast round trip');
ok(G.cast[10].name === 'HEATHER' && G.cast[4].role === 1, 'the whole cast round trips, crew-only included');
ok(G.you.name === 'STEVE' && G.you.body === C.YOU.body && G.you.hair === C.YOU.hair, 'your driver round trip');
ok(G.jobs[0].contact === 1 && G.jobs[5].contact === 0, 'run contacts round trip');
ok(G.car.vtop === 44 && G.car.grip === 1 && G.look.fogk === 0.0135, 'car and look round trip');
ok(G.streetEW[9] === 'BARNES MILL RD' && G.streetNS[7] === 'UNIVERSITY DR', 'street names round trip');
ok(C.RULES.every(r => Math.abs(G.rules[r.key] - r.def) < 1e-6), 'every rule round trips at its default');

/* editing: a new district, a retuned car, one rule, and a gun with no reserve */
const E = JSON.parse(JSON.stringify({ districts: C.DISTRICTS, weapons: C.WEAPONS, types: C.TYPES, jobs: C.JOBS, car: C.CAR, look: C.LOOK,
    streetEW: C.STREET_EW, streetNS: C.STREET_NS, rules: C.ruleDefaults(), story: C.STORY, title: 'Test Town', cast: C.CAST, you: C.YOU }));
E.districts.push({ name: 'THE FARM', kind: 1, x0: 10, y0: 30, x1: 20, y1: 40, hmin: 0, hmax: 0, wall: C.rgb(1, 2, 3), roof: C.rgb(1, 2, 3), trim: C.rgb(4, 5, 6) });
E.car.vtop = 61.5; E.car.steer = 2.4; E.rules.car_hp = 900; E.rules.autoaim = 0.35; E.weapons[0].reserve = 0;
E.jobs[0].seconds = 99; E.jobs[0].name = 'TEST RUN'; E.jobs[0].type = 1;
E.rules.cop_n = 0; E.rules.heat_start = 88; E.police = { body: C.rgb(1, 2, 3), stripe: C.rgb(4, 5, 6), light: C.rgb(7, 8, 9) };
E.rules.ped_n = 0; E.rules.star_heat = 12;
E.you = { name: 'DANA', body: C.rgb(3, 4, 5), pants: C.rgb(6, 7, 8), skin: C.rgb(9, 10, 11), hair: C.rgb(12, 13, 14) };
E.cast[0] = Object.assign({}, E.cast[0], { name: 'THE CLERK', role: 1, line: 'WELCOME TO QUICK MART.' });
E.jobs[0].contact = 4;
E.story.station = 'TEST FM'; E.story.tracks = ['ONE SONG'];
E.cast.push({ name: 'EXTRA', role: 0, body: C.rgb(1, 1, 1), pants: C.rgb(2, 2, 2), skin: C.rgb(3, 3, 3), hair: C.rgb(4, 4, 4), line: 'HI.' });
const b2 = C.build(E), d2 = new DataView(b2.block.buffer), o2 = d2.getUint32(24, true), s2 = d2.getUint32(28, true), G2 = C.parse(b2.block.slice(o2, o2 + s2));
ok(G2.title === 'Test Town' && G2.districts.length === 7 && G2.districts[6].name === 'THE FARM', 'added district');
ok(G2.car.vtop === 61.5 && G2.car.steer === 2.4, 'retuned car');
const near = (a, b) => Math.abs(a - b) < 1e-4;   /* rules are float32 in the ROM */
ok(near(G2.rules.car_hp, 900) && near(G2.rules.autoaim, 0.35) && near(G2.rules.kill_score, C.ruleDefaults().kill_score), 'edited + untouched rules');
ok(G2.weapons[0].reserve === 0, 'zero is kept, not read as "default"');
ok(G2.jobs[0].seconds === 99 && G2.jobs[0].name === 'TEST RUN' && G2.jobs[0].type === 1, 'edited job');
ok(near(G2.rules.cop_n, 0) && near(G2.rules.heat_start, 88), 'edited police rules (0 patrol cars is kept)');
ok(G2.police.body === C.rgb(1, 2, 3) && G2.police.light === C.rgb(7, 8, 9), 'edited patrol paint');
ok(near(G2.rules.ped_n, 0) && near(G2.rules.star_heat, 12), 'edited crowd and star rules');
ok(G2.you.name === 'DANA' && G2.you.hair === C.rgb(12, 13, 14), 'edited driver');
ok(G2.cast.length === 12 && G2.cast[0].name === 'THE CLERK' && G2.cast[0].role === 1 && G2.cast[0].line === 'WELCOME TO QUICK MART.', 'edited and added cast');
ok(G2.cast[11].name === 'EXTRA' && G2.cast[11].line === 'HI.', 'a new person fits the record');
ok(G2.jobs[0].contact === 4, 'edited run contact');

/* story text */
const st = C.parseStory(b2.block.slice(d2.getUint32(36, true), d2.getUint32(36, true) + d2.getUint32(40, true)));
ok(st.prologue.length === C.STORY.prologue.length && st.prologue[0] === C.STORY.prologue[0], 'prologue round trip');
ok(st.briefs[0] === C.JOBS[0].brief && st.radio.length === C.STORY.radio.length, 'brief and radio round trip');
ok(st.station === 'TEST FM' && st.tracks.length === 1 && st.tracks[0] === 'ONE SONG', 'the car radio round trips');
const F = JSON.parse(JSON.stringify(E)); F.story = JSON.parse(JSON.stringify(C.STORY)); F.story.prologue[0] = 'A NEW LINE.';
F.jobs[0].brief = 'EDITED BRIEF';
const b3 = C.build(F), d3 = new DataView(b3.block.buffer);
const st3 = C.parseStory(b3.block.slice(d3.getUint32(36, true), d3.getUint32(36, true) + d3.getUint32(40, true)));
ok(st3.prologue[0] === 'A NEW LINE.' && st3.briefs[0] === 'EDITED BRIEF', 'edited story text');
ok(st3.station === C.STORY.station && st3.tracks.length === C.STORY.tracks.length, 'a block with default radio text still loads');

let threw = false; try { C.parse(new Uint8Array(64)); } catch (e) { threw = true; } ok(threw, 'junk is rejected');
let threw2 = false; try { C.encode({ districts: [], weapons: C.WEAPONS, types: C.TYPES, jobs: C.JOBS }); } catch (e) { threw2 = true; } ok(threw2, 'empty district table is refused');
console.log('richmond64 data writer ok: ' + n + ' checks');
