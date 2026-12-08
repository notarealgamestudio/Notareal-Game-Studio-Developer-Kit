import os, sys
from playwright.sync_api import sync_playwright
PAGE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'dist', 'notareal_studio.html'); ok = fail = 0
def chk(n, c):
    global ok, fail; print(('PASS ' if c else 'FAIL ') + n); ok += bool(c); fail += (not c)
with sync_playwright() as p:
    b = p.chromium.launch(); pg = b.new_page(viewport={'width': 1300, 'height': 900}); errs = []; pg.on('pageerror', lambda e: errs.append(str(e)))
    pg.goto('file://' + os.path.abspath(PAGE)); pg.wait_for_timeout(800)
    pg.evaluate("() => { advSet(false); P = NREngineKit.start(NREngineKit.KITS[0].id, {title:'T'}); tab='templates'; navGrp='Game'; renderAll(); }"); pg.wait_for_timeout(300)
    chk('button says Maker mode', 'Maker mode' in pg.inner_text('#advtoggle'))
    chk('Maker mode hides expert tabs', not any(t in pg.inner_text('.navsub') for t in ['Style lab', 'Console fit', 'Recipes']))
    chk('Maker mode keeps the make path', 'Templates' in pg.inner_text('.navsub'))
    n1 = pg.evaluate("document.querySelectorAll('.navsub .tabbtn').length")
    pg.click('#advtoggle'); pg.wait_for_timeout(300)
    chk('button says Advanced studio', 'Advanced studio' in pg.inner_text('#advtoggle'))
    chk('Advanced studio shows the expert tabs', 'Style lab' in pg.inner_text('.navsub') and pg.evaluate("document.querySelectorAll('.navsub .tabbtn').length") > n1)
    chk('same project in both modes', pg.evaluate("P.meta.title === 'T'"))
    pg.click('#advtoggle'); pg.wait_for_timeout(200); chk('switches back', 'Maker mode' in pg.inner_text('#advtoggle'))
    chk('no page errors', not errs); print(errs[:2]); b.close()
print('maker mode e2e: %d passed, %d failed' % (ok, fail)); sys.exit(1 if fail else 0)
