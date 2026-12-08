"""Browser check for WP-1.3: a changed project is autosaved, the page is reloaded (a crash), and the recover prompt brings it back."""
import os, sys
from playwright.sync_api import sync_playwright
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
URL = 'file://' + ROOT + '/ds/dist/notareal_studio.html'
ok = bad = 0
def t(n, c):
    global ok, bad
    if c: ok += 1
    else: bad += 1; print('FAIL', n)
with sync_playwright() as p:
    b = p.chromium.launch(); ctx = b.new_context(); pg = ctx.new_page(); msgs = []
    pg.on('dialog', lambda d: (msgs.append(d.message), d.accept()))
    pg.goto(URL); pg.wait_for_timeout(800)
    t('no recover prompt on a fresh start', not msgs)
    import json
    ex = json.load(open(ROOT + '/ds/examples/lakewood_run.json')); ex['meta']['title'] = 'Crash Test Game'
    pg.evaluate("""(ex) => { setProject(ex); dirty = true; autosaver.save(P); }""", ex)
    t('autosave wrote a slot', pg.evaluate("() => Object.keys(localStorage).filter(k => k.startsWith('nr_autosave')).length") >= 1)
    pg.evaluate("() => { dirty = false; }")   # let the reload happen without the leave-page dialog
    pg.reload(); pg.wait_for_timeout(1000)
    t('the recover prompt appeared and names the game', any('Crash Test Game' in m for m in msgs))
    t('the project came back', pg.evaluate("() => P && P.meta.title") == 'Crash Test Game')
    # a normal Save clears it, so the prompt does not appear again
    pg.evaluate("() => { download = () => {}; saveFile(); }"); msgs.clear(); pg.evaluate("() => { dirty = false; }"); pg.reload(); pg.wait_for_timeout(800)
    t('after Save there is nothing to recover', not msgs)
    b.close()
print('autosave e2e', ok, 'pass', bad, 'fail'); sys.exit(1 if bad else 0)
