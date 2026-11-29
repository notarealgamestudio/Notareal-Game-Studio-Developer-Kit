/* nrdrive.js - one arcade driving model shared by every Notareal engine.
 * The kart racer, the 3D platformer cars and the vehicle-combat mode all read the same vehicle roster,
 * the same handling presets and the same camera views, so a car handles the same wherever a player finds it.
 *
 *   NRDrive.VEHICLES  the roster (kart, stock car, muscle car, cruiser, van, taxi, police, truck, buggy, exotic, hover)
 *   NRDrive.PRESETS   handling packs: arcade, kart, road trip, simulation, drift
 *   NRDrive.VIEWS     camera views: chase (3rd person), hood (1st person), bumper (1st person, low)
 *   NRDrive.stats(id, preset) -> { top, accel, brake, handling, drag, grip, drift, boost, top3d, accel3d, handling3d, ... }
 *   NRDrive.step(state, input, dt, stats) -> state   state = {v, yaw, boost, charge, drifting, mini}
 *   NRDrive.kmh(v) / NRDrive.time(frames)
 *
 * Pure data and maths: no DOM, no Node APIs, so the studio, the PC export and the tests all run it.
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require !== 'undefined';
    const D = {};
    const clamp = (v, a, b) => v < a ? a : v > b ? b : v;

    /* ---------- the roster ----------
       stats.top / accel / brake / handling are the kart-world numbers (60 fps, track units).
       road.top / accel / handling are metres per second for the 3D worlds. */
    D.VEHICLES = [
        { id: 'kart', name: 'Go-kart', cls: 'Kart', about: 'Tiny, twitchy and quick round a corner. The all-rounder.',
          body: [232, 64, 178], roof: [44, 44, 52], w: 1.3, l: 2.2, h: .7, kind: 'kart',
          stats: { top: 48, accel: .062, brake: .12, handling: .042, drag: .10, weight: .55 },
          road: { top: 17.5, accel: 13, handling: 3.1, brake: 21, drag: 4.2 } },
        { id: 'stock', name: 'Stock car', cls: 'Stock', about: 'A stock-car bruiser: huge top speed, lazy steering.',
          body: [220, 60, 50], roof: [180, 40, 40], w: 2.0, l: 4.3, h: 1.0, kind: 'stock', sign: true,
          stats: { top: 58, accel: .048, brake: .10, handling: .030, drag: .07, weight: 1.3 },
          road: { top: 23, accel: 9.5, handling: 2.1, brake: 18, drag: 2.8 } },
        { id: 'muscle', name: 'Muscle car', cls: 'Muscle', about: 'Long bonnet, hard launch, and it will slide if you ask.',
          body: [42, 96, 208], roof: [32, 68, 164], w: 1.95, l: 4.1, h: 1.05, kind: 'muscle',
          stats: { top: 54, accel: .068, brake: .13, handling: .034, drag: .08, weight: 1.05 },
          road: { top: 19.5, accel: 14, handling: 2.5, brake: 22, drag: 3.4 } },
        { id: 'cruiser', name: 'Cruiser', cls: 'Cruiser', about: 'A big soft convertible built for the open road.',
          body: [244, 196, 92], roof: [120, 74, 46], w: 2.05, l: 4.6, h: 1.0, kind: 'cruiser',
          stats: { top: 52, accel: .052, brake: .11, handling: .032, drag: .075, weight: 1.15 },
          road: { top: 19, accel: 10.5, handling: 2.3, brake: 19, drag: 3.0 } },
        { id: 'sedan', name: 'Sedan', cls: 'Sedan', about: 'A four-door family car: steady and easy to steer.',
          body: [200, 60, 60], roof: [170, 44, 44], w: 1.9, l: 3.7, h: 1.15, kind: 'sedan',
          stats: { top: 46, accel: .055, brake: .14, handling: .040, drag: .10, weight: .9 },
          road: { top: 13, accel: 8, handling: 1.9, brake: 24, drag: 5.0 } },
        { id: 'van', name: 'Van', cls: 'Van', about: 'Tall and slow, but it turns tightly and shrugs off bumps.',
          body: [230, 230, 235], roof: [200, 200, 208], w: 2.05, l: 4.4, h: 1.85, kind: 'van',
          stats: { top: 42, accel: .046, brake: .15, handling: .046, drag: .13, weight: 1.45 },
          road: { top: 11, accel: 6, handling: 2.4, brake: 26, drag: 6.0 } },
        { id: 'taxi', name: 'Taxi', cls: 'Taxi', about: 'Yellow, with a roof sign. Fares not included.',
          body: [250, 205, 60], roof: [230, 180, 40], w: 1.9, l: 3.8, h: 1.2, kind: 'taxi', sign: true,
          stats: { top: 47, accel: .056, brake: .13, handling: .039, drag: .095, weight: .95 },
          road: { top: 14, accel: 8.5, handling: 2.0, brake: 23, drag: 4.8 } },
        { id: 'police', name: 'Police car', cls: 'Police', about: 'Dark blue with a light bar. Fast enough to catch you.',
          body: [40, 60, 150], roof: [235, 235, 245], w: 1.95, l: 4.0, h: 1.2, kind: 'police', lights: true,
          stats: { top: 53, accel: .066, brake: .13, handling: .040, drag: .085, weight: 1.0 },
          road: { top: 18, accel: 12, handling: 2.4, brake: 23, drag: 3.6 } },
        { id: 'truck', name: 'Pickup truck', cls: 'Truck', about: 'Big and heavy: it pushes rivals out of the way.',
          body: [120, 150, 110], roof: [100, 130, 92], w: 2.15, l: 4.6, h: 1.4, kind: 'truck',
          stats: { top: 43, accel: .044, brake: .12, handling: .030, drag: .12, weight: 1.7 },
          road: { top: 10, accel: 5.5, handling: 2.3, brake: 22, drag: 6.5 } },
        { id: 'buggy', name: 'Beach buggy', cls: 'Buggy', about: 'Small, fast, open top and happy on the grass.',
          body: [250, 120, 40], roof: [60, 60, 66], w: 1.7, l: 3.0, h: .95, kind: 'buggy',
          stats: { top: 50, accel: .072, brake: .13, handling: .048, drag: .11, weight: .7 },
          road: { top: 15, accel: 12, handling: 2.6, brake: 22, drag: 4.0 } },
        { id: 'exotic', name: 'Exotic', cls: 'Exotic', about: 'A low wide supercar: the fastest thing in the garage.',
          body: [240, 40, 60], roof: [40, 40, 46], w: 1.9, l: 4.2, h: .85, kind: 'exotic',
          stats: { top: 60, accel: .060, brake: .15, handling: .038, drag: .075, weight: .85 },
          road: { top: 24, accel: 13, handling: 2.8, brake: 26, drag: 3.0 } },
        { id: 'hover', name: 'Hover racer', cls: 'Hover', about: 'No wheels, no friction, no sense. Pure fictional speed.',
          body: [120, 240, 255], roof: [60, 90, 160], w: 1.7, l: 3.6, h: .55, kind: 'hover',
          stats: { top: 56, accel: .078, brake: .18, handling: .052, drag: .05, weight: .6 },
          road: { top: 21, accel: 16, handling: 3.4, brake: 28, drag: 2.4 } }
    ];
    D.vehicleIds = D.VEHICLES.map(v => v.id);
    D.info = id => D.VEHICLES.find(v => v.id === id) || D.VEHICLES[0];

    /* ---------- handling presets ---------- */
    D.PRESETS = [
        { id: 'arcade', name: 'Arcade', about: 'The default: quick to learn, forgiving, always fun.',
          top: 1, top3d: 1, accel: 1, accel3d: 1, brake: 1, handling: 1, handling3d: 1, grip: 1, drift: 1, boost: 1, weight: 1 },
        { id: 'kart', name: 'Kart party', about: 'Kart-racing feel: snappy steering and a big mini-turbo when you drift.',
          top: .98, top3d: 1, accel: 1.12, accel3d: 1.1, brake: 1.1, handling: 1.22, handling3d: 1.2, grip: 1.08, drift: 1.45, boost: 1.4, weight: .95 },
        { id: 'roadtrip', name: "Road trip", about: 'High top speed, loose rear, long powerslides.',
          top: 1.08, top3d: 1.08, accel: .96, accel3d: .96, brake: .9, handling: .86, handling3d: .86, grip: .86, drift: 1.7, boost: 1.6, weight: 1.05 },
        { id: 'simulation', name: 'Simulation', about: 'Heavier cars, strong brakes, grip that punishes a sloppy corner.',
          top: .92, top3d: .92, accel: .82, accel3d: .82, brake: 1.4, handling: .8, handling3d: .8, grip: 1.35, drift: .55, boost: .7, weight: 1.2 },
        { id: 'drift', name: 'Drift king', about: 'Loose everywhere: hold the drift button and live sideways.',
          top: 1.02, top3d: 1.02, accel: 1.02, accel3d: 1.02, brake: 1, handling: 1.1, handling3d: 1.1, grip: .7, drift: 2.2, boost: 1.8, weight: .9 }
    ];
    D.preset = id => D.PRESETS.find(p => p.id === id) || D.PRESETS[0];

    /* ---------- cameras ---------- */
    D.VIEWS = [
        { id: 'chase', name: '3rd person · chase', about: 'Behind and above the car: see the road and what is chasing you.', dist: 6.4, height: 3.0, first: false, fov: 1.1 },
        { id: 'hood', name: '1st person · hood', about: 'Eyes just over the bonnet: the classic road-trip view.', dist: .25, height: 1.12, first: true, fov: 1.03 },
        { id: 'bumper', name: '1st person · bumper', about: 'Low and fast, millimetres off the tarmac.', dist: .05, height: .62, first: true, fov: .98 }
    ];
    D.view = id => D.VIEWS.find(v => v.id === id) || D.VIEWS[0];

    /* ---------- resolved stats ---------- */
    D.stats = (id, presetId) => {
        const v = D.info(id), p = D.preset(presetId), s = v.stats, r = v.road;
        return {
            id: v.id, name: v.name, cls: v.cls, preset: p.id,
            top: s.top * p.top, accel: s.accel * p.accel, brake: s.brake * p.brake, handling: s.handling * p.handling,
            drag: s.drag, weight: s.weight * p.weight, grip: p.grip, drift: p.drift, boost: p.boost,
            top3d: r.top * p.top3d, accel3d: r.accel * p.accel3d, handling3d: r.handling * p.handling3d,
            brake3d: r.brake * p.brake, drag3d: r.drag
        };
    };

    /* one integration step. state is mutated and returned. input: {gas, brake, steer, drift} */
    D.step = (st, input, dt, stats) => {
        const s = stats || D.stats('kart', 'arcade');
        dt = clamp(dt || 1 / 60, .001, .1);
        st.boost = Math.max(0, st.boost || 0);
        if (st.boost > 0) st.boost -= dt;
        st.charge = Math.max(0, st.charge || 0);
        const gas = input.gas ? 1 : 0, brake = input.brake ? 1 : 0, steer = clamp(input.steer || 0, -1, 1), f = dt * 60;
        const top = s.top * (st.boost > 0 ? 1 + .3 * s.boost : 1);
        /* the roster's accel / brake / handling are 60 fps numbers, the same ones the kart engine feeds its own step */
        if (gas) st.v += s.accel * f;
        if (brake && !gas) st.v -= s.brake * f;
        if (!gas && !brake) st.v -= Math.sign(st.v) * Math.min(Math.abs(st.v), s.drag * f);
        if (st.v > top) st.v -= (st.v - top) * Math.min(1, 4 * dt);
        st.v = clamp(st.v, -top * .42, top);
        const speedF = clamp(Math.abs(st.v) / Math.max(.001, s.top), 0, 1);
        const sliding = input.drift && Math.abs(st.v) > s.top * .24 && Math.abs(steer) > .12;
        if (sliding) {
            st.drifting = true;
            st.charge = Math.min(1.5, st.charge + dt * (.7 + Math.abs(steer) * .65) * s.drift);
            st.yaw += steer * s.handling * 1.35 * f * (st.v < 0 ? -1 : 1) * (.5 + speedF * .5) * s.grip;
            st.v *= 1 - .22 * dt;
        } else {
            if (st.drifting && st.charge > .55) {
                const mini = Math.min(1.5, st.charge);
                st.boost = Math.max(st.boost, .3 + mini * .7 * s.boost);
                st.mini = mini;
            }
            st.drifting = false; st.charge = 0;
            st.yaw += steer * s.handling * f * (st.v < 0 ? -1 : 1) * (.3 + speedF * .7);
        }
        st.speed = Math.abs(st.v);
        return st;
    };

    D.kmh = v => Math.round(Math.abs(v) * 8);
    D.time = frames => { const s = Math.max(0, frames) / 60; return Math.floor(s / 60) + ':' + (s % 60).toFixed(2).padStart(5, '0'); };
    D.rankWord = n => n === 1 ? '1st' : n === 2 ? '2nd' : n === 3 ? '3rd' : n + 'th';

    if (isNode) module.exports = D; else root.NRDrive = D;
})(typeof window !== 'undefined' ? window : globalThis);
