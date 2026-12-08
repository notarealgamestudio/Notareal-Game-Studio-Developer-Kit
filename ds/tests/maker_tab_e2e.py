"""WP-2.4: the Maker levels tab in the studio (Playwright). Template -> tab shows only maker tools -> paint -> check -> save .nrl -> the saved bytes load back identically."""
import os, sys, json
from playwright.sync_api import sync_playwright
HERE = os.path.dirname(os.path.abspath(__file__)); PAGE = 'file://' + os.path.abspath(os.path.join(HERE, '../launcher/studio.html'))
ok = fail = 0
def chk(n, c, i=''):
    global ok, fail; print(('PASS ' if c else 'FAIL ') + n + (' ' + str(i) if i else '')); ok += bool(c); fail += (not c)
with sync_playwright() as p:
    b = p.chromium.launch(); pg = b.new_page(viewport={'width': 1300, 'height': 900}); errs = []
    pg.on('pageerror', lambda e: errs.append(str(e))); pg.goto(PAGE); pg.wait_for_timeout(800)
    pg.evaluate("localStorage.clear()")
    pg.evaluate("(() => { useTemplate('somari_maker', { console: 'ds', title: 'MY MAKER' }); })()"); pg.wait_for_timeout(500)
    chk('template creates a maker project', pg.evaluate("!!(P && P.maker && P.maker.levels.length === 1)"))
    chk('workspace opens on the maker tab', pg.evaluate("tab") == 'maker', pg.evaluate("tab"))
    chk('engine workspace shows maker tab and not the platformer or RPG editors', pg.evaluate("NRScope.show(P,'maker') && !NRScope.show(P,'level') && !NRScope.show(P,'world')"))
    pg.evaluate("renderAll()"); pg.wait_for_timeout(300)
    chk('canvas is drawn at 20px per tile', pg.evaluate("(() => { const c = document.querySelector('main canvas, #main canvas, canvas'); return !!c && c.width === 100 * 20 && c.height === 12 * 20; })()"))
    box = pg.evaluate("(() => { const c = document.querySelector('canvas'); c.scrollIntoView(); const r = c.getBoundingClientRect(); return [r.left, r.top, r.width, r.height]; })()")
    sx = lambda col: box[0] + (col + .5) * box[2] / 100; sy = lambda row: box[1] + (row + .5) * box[3] / 12
    pg.evaluate("MKS.tool='tile'; MKS.tile = NRMaker.TILES.indexOf('COIN')")
    pg.mouse.move(sx(10), sy(8)); pg.mouse.down(); pg.mouse.move(sx(14), sy(8), steps=6); pg.mouse.up()
    chk('dragging paints a row of coins', pg.evaluate("[10,11,12,13,14].every(c => P.maker.levels[0].t[8][c] === 10)"))
    pg.mouse.click(sx(12), sy(8), button='right')
    chk('right-click erases', pg.evaluate("P.maker.levels[0].t[8][12] === 0"))
    pg.evaluate("MKS.tool='obj'; MKS.obj = 1"); pg.mouse.click(sx(20), sy(9))
    chk('enemy tool places a walker', pg.evaluate("P.maker.levels[0].o[9][20] === 1"))
    pg.evaluate("MKS.tool='tile'; MKS.tile = NRMaker.TILES.indexOf('START')"); pg.mouse.click(sx(30), sy(9))
    chk('placing a second start moves the first (only one start)', pg.evaluate("(() => { let n = 0; P.maker.levels[0].t.forEach(r => r.forEach(v => { if (v === 12) n++; })); return n === 1 && P.maker.levels[0].t[9][30] === 12; })()"))
    pg.evaluate("for (let c = 40; c < 46; c++) { P.maker.levels[0].t[10][c] = 0; P.maker.levels[0].t[11][c] = 0; } renderAll()"); pg.wait_for_timeout(200)
    pg.get_by_text('Check level').click(); pg.wait_for_timeout(200)
    chk('check reports the gap that cannot be crossed', 'gap' in pg.inner_text('pre').lower(), pg.inner_text('pre')[:80])
    pg.evaluate("makerFill(P.maker.levels[0]); renderAll()"); pg.get_by_text('Check level').click(); pg.wait_for_timeout(200)
    chk('after flattening the ground the check passes', 'looks playable' in pg.inner_text('pre').lower(), pg.inner_text('pre')[:80])
    pg.get_by_text('+ New level').click(); pg.wait_for_timeout(200)
    chk('a second level can be added', pg.evaluate("P.maker.levels.length === 2 && MKS.cur === 1"))
    res = pg.evaluate("(() => { const L = P.maker.levels[0], b = NRMaker.toNrl(L), r = NRMaker.fromNrl(b); return JSON.stringify(r.t) === JSON.stringify(L.t) && JSON.stringify(r.o) === JSON.stringify(L.o); })()")
    chk('saved level bytes load back identically in the studio', res)
    pg.evaluate("setProject(NRProject.fromJSON ? P : P)") if False else None
    chk('no page errors', not errs, errs[:2])
    b.close()
print('maker tab e2e: %d passed, %d failed' % (ok, fail)); sys.exit(1 if fail else 0)
