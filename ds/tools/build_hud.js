#!/usr/bin/env node
// usage: node ds/tools/build_hud.js layout.json out.h [TABLE_NAME] [console]   (WP-5.3) compiles the studio's HUD layout to a C table for nrhud.h
const fs = require('fs'), L = require('../kit/nrhudlayout.js'); const [src, out, name, con] = process.argv.slice(2);
if (!src || !out) { console.error('usage: build_hud.js layout.json out.h [NAME] [console]'); process.exit(2); }
const j = JSON.parse(fs.readFileSync(src, 'utf8')), list = Array.isArray(j) ? j : j.pieces; const e = L.validate(list, con || j.console || 'ds');
if (e.length) { e.forEach(x => console.error('error: ' + x)); process.exit(1); }
const r = L.compile(list, name || 'NR_HUD'); fs.writeFileSync(out, r.header); console.log(out + ': ' + list.length + ' pieces');
