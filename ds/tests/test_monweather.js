// Weather: nine kinds of data, a road picks one, and a battle runs under it.
// node tests/test_monweather.js
const fs = require('fs'), path = require('path');
const M = require('../kit/nrmon.js'), C = require('../kit/nrmon_care.js'), B = require('../kit/nrmon_battle.js'), WX = require('../kit/nrmon_weather.js');
let pass = 0, fail = 0;
const t = (n, fn) => { try { fn(); pass++; console.log('PASS ' + n); } catch (e) { fail++; console.log('FAIL ' + n + ': ' + e.message); } };
const ok = (v, m) => { if (!v) throw new Error(m || 'not true'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m || '') + ' expected ' + b + ', got ' + a); };
const txt = p => fs.readFileSync(path.join(__dirname, '..', p), 'utf8');
const proj = () => ({ mon: M.defaultProject() });
const run = P => { const r = C.newRun(P, 7); while (r.party.length < 1) r.party.push(C.newMon(P, 1, 12)); return r; };

t('there are nine kinds, ids unique, clear does nothing', () => {
    const P = proj(), kinds = WX.kinds(P);
    eq(kinds.length, 9, 'kinds');
    eq(new Set(kinds.map(k => k.id)).size, kinds.length, 'unique ids');
    const clear = WX.of(P, 0);
    eq(WX.damage(P, clear.id, 3), 1, 'clear leaves damage alone');
    eq(WX.chip(P, clear.id, { t1: 1, t2: 0 }), 0, 'and does not chip');
    eq(WX.accMul(P, clear.id), 1, 'and does not blur');
});

t('rain strengthens Tide and weakens Ember, sun does the reverse', () => {
    const P = proj(), rain = WX.kinds(P).find(k => k.key === 'rain'), sun = WX.kinds(P).find(k => k.key === 'sun');
    ok(WX.damage(P, rain.id, 3) > 1, 'Tide in rain: ' + WX.damage(P, rain.id, 3));
    ok(WX.damage(P, rain.id, 2) < 1, 'Ember in rain: ' + WX.damage(P, rain.id, 2));
    ok(WX.damage(P, sun.id, 2) > 1, 'Ember in sun: ' + WX.damage(P, sun.id, 2));
    ok(WX.damage(P, sun.id, 3) < 1, 'Tide in sun: ' + WX.damage(P, sun.id, 3));
});

t('a sandstorm chips everything that is not stone, frost or beast', () => {
    const P = proj(), sand = WX.kinds(P).find(k => k.key === 'sand');
    ok(WX.chip(P, sand.id, { t1: 1, t2: 0 }) > 0, 'a bloom monster is hurt');
    eq(WX.chip(P, sand.id, { t1: 5, t2: 0 }), 0, 'stone is safe');
    eq(WX.chip(P, sand.id, { t1: 4, t2: 3 }), 0, 'frost is safe');
    eq(WX.chip(P, sand.id, { t1: 10, t2: 0 }), 0, 'beast is safe');
});

t('accuracy, catching and encounters come from the row', () => {
    const P = proj(), kinds = WX.kinds(P);
    const storm = kinds.find(k => k.key === 'storm'), fog = kinds.find(k => k.key === 'fog');
    ok(WX.accMul(P, storm.id) < 1 && WX.accMul(P, fog.id) < 1, 'both blur the fight');
    ok(WX.encMul(P, storm.id) > 1, 'a storm brings them out');
    ok(WX.catchMul(P, fog.id) > 1, 'fog helps a catch');
});

t('a road picks its weather and a road without one uses the default', () => {
    const P = proj(), m = M.normalize(P);
    m.routes[0].weather = 5;
    eq(WX.at(P, m.routes[0].id), 5, 'route 1 runs under the storm');
    for (const r of m.routes.slice(1)) r.weather = null;
    P.mon.weather.default = 3;
    eq(WX.at(P, m.routes[1].id), 3, 'the others fall back to the default');
    m.routes[1].weather = 0;
    eq(WX.at(P, m.routes[1].id), 0, 'an explicit clear beats the default');
});

t('a battle starts under the weather, damages by it and counts it down', () => {
    const P = proj(), r = run(P), m = M.normalize(P);
    r.party[0].hp = r.party[0].maxhp;
    const st = B.begin(P, r, { species: 4, level: 10, seed: 11, weather: 1 });
    eq(st.weather, 1, 'rain');
    eq(st.weatherTurns, WX.cfg(P).turns, 'a full spell');
    ok(st.log.some(l => /Rain/.test(l)), 'the log says so: ' + st.log.slice(0, 3).join(' | '));
    const before = r.party[0].hp;
    B.action(P, st, { kind: 'move', i: 0 });
    eq(st.weatherTurns, WX.cfg(P).turns - 1, 'a turn spent');
    const st2 = B.begin(P, r, { species: 4, level: 10, seed: 11, weather: 3 });
    const hp = st2.own.hp;
    B.action(P, st2, { kind: 'item', id: (M.normalize(P).items.find(i => i.kind === 1) || {}).id || 1 });
    ok(st2.log.some(l => /Sandstorm/.test(l)), 'the sandstorm is mentioned');
});

t('a spell clears when its turns run out', () => {
    const P = proj(), r = run(P);
    const st = B.begin(P, r, { species: 4, level: 8, seed: 5, weather: 4 });
    const turns = WX.cfg(P).turns;
    let said = [];
    for (let i = 0; i < turns; i++) said = WX.tick(P, st).msgs;
    eq(st.weather, 0, 'cleared after ' + turns + ' ticks');
    ok(said.some(l => /clears/i.test(l)), 'and said so: ' + said.join(' | '));
});

t('chip damage can faint a monster and the battle notices', () => {
    const P = proj(), r = run(P), st = B.begin(P, r, { species: 4, level: 8, seed: 5, weather: 3 });
    st.own.hp = 1;
    const w = WX.tick(P, st);
    eq(w.fainted.indexOf('own') >= 0, true, 'the chip finished it');
    ok(w.msgs.length > 0, 'a message was made: ' + w.msgs[0]);
});

t('weather is project data and does not travel in the cartridge block', () => {
    const P = proj(), plain = proj();
    P.mon.weather.kinds[0].chip = 0.02;
    eq(M.build(P, {}).used, M.build(plain, {}).used, 'the block size is the same');
    eq(M.build(P, {}).sections.META.length, 44, 'no weather section exists');
    const old = proj();
    delete old.mon.weather;
    M.normalize(old);
    ok(old.mon.weather && old.mon.weather.kinds.length === 9, 'an older project gets the table back');
});

t('the preflight reads the weather table and the routes', () => {
    const P = proj();
    ok(WX.verify(P).ok, 'the default passes');
    P.mon.weather.kinds[1].boostMul = 0;
    eq(WX.verify(P).ok, false, 'a zero multiplier is caught');
    P.mon.weather.kinds[1].boostMul = 1.5;
    M.normalize(P).routes[0].weather = 99;
    eq(WX.verify(P).ok, false, 'a route pointing at a missing kind is caught');
});

t('the studio carries the weather editor and the route picker', () => {
    ok(/nrmon_weather\.js/.test(txt('editor/build_editor.py')), 'the module is bundled');
    const ed = txt('editor/editor_mon.js');
    ok(/monWeatherOptions\(/.test(ed), 'the option list');
    ok(/monSelect\('Weather', r\.weather/.test(ed), 'a road picks its weather');
    ok(/NRMonWeather\.kinds\(P\)/.test(ed), 'every kind is editable');
    ok(/weatherTurns/.test(ed), 'the battle shows the spell');
});

console.log('\n' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
