"""WP-3.3: the Maker tab's Run / Run + test buttons, in the studio served by the desktop server (needs it on 127.0.0.1:8791: `NR_PORT=8791 node launcher/server.js`).
The exported ROM starts in the built-in DS player; the bot taps through the menus (touch needs desmume_pointer_type=touch), starts the studio level and checks the picture at each step.
Picture-level checks only, no hardware."""
import sys, time, urllib.request
from playwright.sync_api import sync_playwright
URL = 'http://127.0.0.1:8791/'
try: urllib.request.urlopen(URL, timeout=3)
except Exception: print('SKIP studio server not running on 8791'); sys.exit(0)
ok = fail = 0
def chk(n, c, i=''):
    global ok, fail; print(('PASS ' if c else 'FAIL ') + n + (' ' + str(i) if i else '')); ok += bool(c); fail += (not c)
with sync_playwright() as p:
    b = p.chromium.launch(args=['--enable-unsafe-swiftshader', '--use-gl=swiftshader', '--autoplay-policy=no-user-gesture-required']); pg = b.new_page(viewport={'width': 1300, 'height': 950}); errs = []
    pg.on('pageerror', lambda e: errs.append(str(e))); pg.goto(URL); pg.wait_for_function('typeof makerRunTest==="function" && typeof emuOpen==="function"', timeout=30000); pg.evaluate('localStorage.clear()')
    pg.evaluate("useTemplate('somari_maker', { console: 'ds', title: 'RUN TEST' })"); pg.wait_for_timeout(500)
    pg.evaluate("(() => { const L = P.maker.levels[0]; L.name = 'STUDIO ONE'; for (let c = 6; c < 15; c++) L.t[9][c] = 10; })()")
    chk('Run and Run + test buttons are on the tab', pg.locator('[data-maker-run]').count() == 1 and pg.locator('[data-maker-bot]').count() == 1)
    pg.locator('[data-maker-bot]').scroll_into_view_if_needed(); pg.locator('[data-maker-bot]').click()
    pg.wait_for_function("(document.getElementById('maker-test-out')||{}).textContent && /^(PASS|FAIL|Could not|Not run)/.test(document.getElementById('maker-test-out').textContent)", timeout=240000)
    txt = pg.evaluate("document.getElementById('maker-test-out').textContent"); print(txt)
    chk('the bot run passes: started, left the title, opened the level list, started the level, ran', txt.startswith('PASS'), txt[:60])
    chk('every step reported', all(k in txt for k in ['title screen drew', 'touch leaves the title', 'Build levels opens', 'A starts your first level', 'holding right runs']) and '✗' not in txt)
    chk('the run is recorded in the project build log', pg.evaluate("(P.build.log || []).some(r => r.kit === 'ds_maker2d' && r.ok)"))
    errs = [e for e in errs if 'Wake Lock' not in e]; chk('no page errors', not errs, errs[:2]); b.close()
print('maker run e2e: %d passed, %d failed' % (ok, fail)); sys.exit(1 if fail else 0)
