/* test_build_stamp.js - the build-stamp guard (docs/HANDOFF.md §4b, step 4).
 *
 * The packaged page (ds/launcher/studio.html) and the desktop program (ds/launcher/desktop/launcher.cjs, which
 * inlines that page at build time) are build output. They have shipped stale before: the page was 86 minutes old
 * and carried no Bmac panel, and launcher/studio.html once kept pre-web-research game menu while the sources had
 * moved on. Copying one of them by hand, or building the bundle and forgetting the desktop copy, is how that
 * happens, so this fails when they disagree with each other, with ds/VERSION, or with a fresh build in ds/dist.
 *
 * ds/dist/notareal_studio.html is gitignored: it only exists here after `python3 editor/build_editor.py`, and CI
 * never produces it, so the dist comparison only runs where someone has just built the page. Refresh the packaged
 * copies from that build with the recipe in docs/HANDOFF.md §4b; never by editing them.
 */
const fs = require('fs'), path = require('path');
let pass = 0, fail = 0; const ok = (c, m) => { c ? pass++ : (fail++, console.log('FAIL', m)); };
const skip = m => console.log('SKIP', m);
const root = path.join(__dirname, '..');
const read = p => { try { return fs.readFileSync(path.join(root, p), 'utf8'); } catch (e) { return null; } };
const stamp = (src, name) => { const m = src && src.match(new RegExp('const ' + name + '="([^"]*)"')); return m ? m[1] : null; };

const VERSION = String(read('VERSION') || '').trim();
ok(/^\d+\.\d+$/.test(VERSION), 'ds/VERSION states a version (' + VERSION + ')');

const page = read('launcher/studio.html'), desktop = read('launcher/desktop/launcher.cjs'), dist = read('dist/notareal_studio.html');
const copies = [['launcher/studio.html', page], ['launcher/desktop/launcher.cjs', desktop]];
const seen = [];
for (const [name, src] of copies) {
    if (!src) { skip(name + ' is not in this checkout'); continue; }
    const b = stamp(src, 'NR_BUILD'), v = stamp(src, 'NR_VERSION');
    ok(!!b && !!v, name + ' carries NR_BUILD and NR_VERSION (' + b + ' / ' + v + ')');
    ok(v === VERSION, name + ' states ds/VERSION, not a stale number (' + v + ' vs ' + VERSION + ')');
    if (b && v) seen.push([name, b, v]);
}
if (seen.length === 2) {
    ok(seen[0][1] === seen[1][1], 'the packaged page and the desktop program carry the same build (' + seen[0][1] + ' vs ' + seen[1][1] + ')');
    ok(seen[0][2] === seen[1][2], 'the packaged page and the desktop program carry the same version');
}
/* a fresh build in ds/dist must not be newer than what ships in the packaged copies */
if (!dist) skip('no ds/dist/notareal_studio.html here (build it with `python3 editor/build_editor.py`); the packaged copies were not compared to a build');
else {
    const b = stamp(dist, 'NR_BUILD'), v = stamp(dist, 'NR_VERSION');
    ok(!!b && !!v, 'the fresh build carries NR_BUILD and NR_VERSION (' + b + ' / ' + v + ')');
    ok(v === VERSION, 'the fresh build states ds/VERSION');
    seen.forEach(([name, pb, pv]) => {
        ok(pb === b, name + ' carries the same build stamp as ds/dist/notareal_studio.html (' + pb + ' vs ' + b + '): refresh the packaged copies from the fresh build, never by hand (docs/HANDOFF.md §4b)');
    });
}
console.log(`\nbuild stamp: ${pass} passed, ${fail} failed`);
process.exit(fail ? 1 : 0);
