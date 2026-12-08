"""Browser check for WP-2.5: the Logic tab builds a rule, shows plain errors, and the Test box runs it."""
import os, sys, json
from playwright.sync_api import sync_playwright
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
URL = 'file://' + ROOT + '/ds/dist/notareal_studio.html'
ok = bad = 0
def t(n, c):
    global ok, bad
    if c: ok += 1
    else: bad += 1; print('FAIL', n)
ex = json.load(open(ROOT + '/ds/examples/lakewood_run.json'))
with sync_playwright() as p:
    b = p.chromium.launch(); pg = p.chromium.launch().new_page() if False else b.new_page(); errs = []
    pg.on('pageerror', lambda e: errs.append(str(e))); pg.on('dialog', lambda d: d.accept())
    pg.goto(URL); pg.wait_for_timeout(600)
    pg.evaluate("(ex) => { setProject(ex); tab = 'logic'; renderAll(); }", ex)
    t('the Logic tab renders for a project', pg.locator('text=Logic: make things happen').count() == 1)
    t('no logic means the tab is honest that no console runs it yet', pg.locator('text=No console engine runs them yet').count() == 1)
    pg.evaluate("() => { const lg = P.logic; lg.symbols.objects.push('gate', 'chest'); lg.symbols.items.push('key'); lg.symbols.sfx.push('ding'); lg.rules.push({ id: 1, name: 'Open the gate', trigger: { type: 'touch_object', object: 'chest' }, conditions: [{ type: 'has_item', item: 'key' }], actions: [{ type: 'hide_object', object: 'gate' }, { type: 'play_sound', sfx: 'ding' }], else: [] }, { id: 2, name: 'Get key', trigger: { type: 'enter_area', x: 0, y: 0, w: 3, h: 3 }, conditions: [], actions: [{ type: 'give_item', item: 'key' }], else: [] }); renderAll(); }")
    t('the rule shows as WHEN / IF / DO blocks', pg.locator('text=WHEN').count() >= 2 and pg.locator('select option', has_text='Hide an object').count() >= 1 and pg.locator('input[value="Open the gate"]').count() == 1)
    t('the rules are reported consistent', pg.locator('text=The rules are consistent').count() == 1)
    pg.locator('pre').locator('xpath=preceding::select[1]').select_option(label='chest')
    pg.locator('button', has_text='Touch').first.click()
    t('touching the chest without the key does nothing', pg.locator('pre').inner_text().count('nothing') >= 1)
    pg.locator('button', has_text='Walk here').click(); pg.locator('button', has_text='Touch').first.click()
    txt = pg.locator('pre').inner_text(); t('after getting the key, touching the chest hides the gate and plays the sound', 'hide gate; play ding' in txt)
    # a broken rule is explained in plain words
    pg.evaluate("() => { P.logic.rules[0].actions.push({ type: 'hide_object', object: 'dragon' }); renderAll(); }")
    t('a rule that names something that does not exist is explained', pg.locator('text=no object called "dragon"').count() == 1)
    # the nr project check still passes
    t('project still validates', pg.evaluate("() => NRProject.validate(P).ok"))
    t('no page errors', not errs)
    if errs: print(errs[:3])
    b.close()
print('logic editor e2e', ok, 'pass', bad, 'fail'); sys.exit(1 if bad else 0)
