import os, sys
from playwright.sync_api import sync_playwright
PAGE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'dist', 'notareal_studio.html'); ok = fail = 0
def chk(n, c):
    global ok, fail; print(('PASS ' if c else 'FAIL ') + n); ok += bool(c); fail += (not c)
with sync_playwright() as p:
    b = p.chromium.launch(); pg = b.new_page(viewport={'width': 1300, 'height': 950}); errs = []; pg.on('pageerror', lambda e: errs.append(str(e)))
    pg.goto('file://' + os.path.abspath(PAGE)); pg.wait_for_timeout(1000)
    pg.click('#new'); pg.wait_for_timeout(300)
    chk('wizard opens on step 1', 'what do you want to make?' in pg.inner_text('.modal').lower())
    pg.fill('.modal input.wide', 'a zombie survival game'); pg.wait_for_timeout(200)
    chk('idea gives suggestions', 'Survival' in pg.inner_text('.modal') or 'survival' in pg.inner_text('.modal').lower())
    pg.click('.modal .cards.small .card >> nth=0'); pg.click('.modal button:has-text("Next")'); pg.wait_for_timeout(200)
    chk('step 2 lists platforms', 'which console or computer?' in pg.inner_text('.modal').lower())
    pg.click('.modal button:has-text("Help me choose")'); pg.wait_for_timeout(200)
    chk('help me choose gives a reason', '🧭' in pg.inner_text('.modal'))
    pg.click('.modal button:has-text("Next")'); pg.wait_for_timeout(200)
    chk('capability report before creating', 'can do for this game' in pg.inner_text('.modal').lower() and 'screen:' in pg.inner_text('.modal').lower())
    pg.click('.modal button:has-text("Looks good")'); pg.wait_for_timeout(200); pg.click('.modal button:has-text("Next")'); pg.wait_for_timeout(200)
    pg.fill('.modal input.wide >> nth=0', 'Wizard Test'); pg.click('.modal button:has-text("Create my game")'); pg.wait_for_timeout(1500)
    chk('project created and named', pg.evaluate("!!P && P.meta.title === 'Wizard Test'"))
    chk('timeline loop exists', pg.evaluate("(P.timeline||[]).length > 0"))
    chk('checklist shows for the new game', 'Checklist' in pg.inner_text('#checklist'))
    chk('memory note recorded', pg.evaluate("P.nr && P.nr.memory && P.nr.memory.notes.some(n => /New Game Wizard/.test(n.text))"))
    # every genre x its first platform builds
    bad = pg.evaluate("""() => { const out = []; for (const g of NRTemplates.all()) { const pf = NRWizard.platformsFor(g.id); if (!pf.length) { out.push(g.id + ': no platform'); continue; } try { const r = NRWizard.report(g.id, pf[0].id); if (!r.name) out.push(g.id + ': no report'); } catch (e) { out.push(g.id + ': ' + e.message); } } return out; }""")
    chk('every game type has a platform and a report ' + str(bad[:3]), not bad)
    bad2 = pg.evaluate("""() => { const bad = [], hero = (LIB.sprites.find(x => /hero|player/i.test(x.id)) || LIB.sprites[0]).id; for (const g of NRTemplates.all()) { const pf = NRWizard.platformsFor(g.id); if (!pf.length) continue; try { window.WIZ_NEW = true; createFromWizard({ console: pf[0].id, genre: g.id, style: 'classic', hero, music: null, title: 'T', author: '' }); if (!P || !P.meta) bad.push(g.id + ': no project'); } catch (e) { bad.push(g.id + ': ' + e.message); } } return bad; }""")
    chk('every game type can actually be created through the wizard path ' + str(bad2[:3]), not bad2)
    pg.screenshot(path='/tmp/wizard.png')
    chk('no page errors', not errs); print(errs[:2]); b.close()
print('wizard e2e: %d passed, %d failed' % (ok, fail)); sys.exit(1 if fail else 0)
