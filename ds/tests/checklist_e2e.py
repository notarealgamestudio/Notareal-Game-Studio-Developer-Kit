import os, sys
from playwright.sync_api import sync_playwright
PAGE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'dist', 'notareal_studio.html'); ok = fail = 0
def chk(n, c):
    global ok, fail; print(('PASS ' if c else 'FAIL ') + n); ok += bool(c); fail += (not c)
with sync_playwright() as p:
    b = p.chromium.launch(); pg = b.new_page(viewport={'width': 1300, 'height': 900}); errs = []; pg.on('pageerror', lambda e: errs.append(str(e)))
    pg.goto('file://' + os.path.abspath(PAGE)); pg.wait_for_timeout(1000)
    chk('hidden with no project', pg.evaluate("getComputedStyle(document.getElementById('checklist')).display === 'none' || !document.getElementById('checklist').textContent"))
    pg.evaluate("() => { P = NREngineKit.start(NREngineKit.KITS[0].id, {title:'T'}); renderAll(); }"); pg.wait_for_timeout(300)
    chk('strip shows after a project opens', 'Checklist' in pg.inner_text('#checklist') and ' done' in pg.inner_text('#checklist'))
    pg.click('#checklist >> text=Checklist'); pg.wait_for_timeout(200)
    chk('opens a full list', 'Next up' in pg.inner_text('#checklist') or 'Done (' in pg.inner_text('#checklist'))
    pg.evaluate("() => { P.timeline = []; renderAll(); }"); pg.wait_for_timeout(200)
    t = pg.inner_text('#checklist'); chk('list updates when the project changes', 'Blocked' in t or 'Next up' in t)
    pg.click('#checklist summary'); pg.fill('#checklist input', 'Hero is Steve'); pg.press('#checklist input', 'Enter'); pg.wait_for_timeout(200)
    chk('a note added in the panel is kept in the project', pg.evaluate("P.nr && P.nr.memory && P.nr.memory.notes.some(n => n.text === 'Hero is Steve')"))
    chk('and shows in what Joy knows', 'Hero is Steve' in pg.inner_text('#checklist'))
    pg.screenshot(path='/tmp/checklist.png')
    chk('no page errors', not errs); print(errs[:2]); b.close()
print('checklist e2e: %d passed, %d failed' % (ok, fail)); sys.exit(1 if fail else 0)
