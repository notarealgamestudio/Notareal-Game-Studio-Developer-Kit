#!/usr/bin/env node
// usage: node ds/tools/build_dialog.js script.dlg out.h   (WP-5.2) compiles a branching dialogue to a C header for nrdialog.h
const fs = require('fs'), D = require('../kit/nrdialog.js'); const [src, out] = process.argv.slice(2);
if (!src || !out) { console.error('usage: build_dialog.js script.dlg out.h'); process.exit(2); }
const r = D.compile(fs.readFileSync(src, 'utf8')); (r.warnings || []).forEach(w => console.error('warning: ' + w));
if (!r.ok) { r.errors.forEach(e => console.error('error: ' + e)); process.exit(1); }
fs.writeFileSync(out, r.header); console.log(out + ': ' + r.bytes.length + ' bytes, ' + Object.keys(r.entries).length + ' entries');
