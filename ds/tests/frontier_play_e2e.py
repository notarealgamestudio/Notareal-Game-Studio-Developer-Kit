import asyncio, os
from playwright.async_api import async_playwright
HERE = os.path.dirname(os.path.abspath(__file__)); BUNDLE = 'file://' + os.path.join(os.path.dirname(HERE), 'dist', 'notareal_studio.html')
async def m():
  async with async_playwright() as p:
    b = await p.chromium.launch(); pg = await b.new_page(viewport={'width': 1500, 'height': 1100}); errs = []; R = []
    pg.on('pageerror', lambda e: errs.append(str(e)))
    await pg.goto(BUNDLE); await pg.wait_for_timeout(500)
    await pg.evaluate("dirty=false;useTemplate('kart_racing',{title:'Frontier Test'});P.console='n64';P.arcade=null;tab='frontier';renderAll()"); await pg.wait_for_timeout(400)
    R.append(('Play button is on the Frontier tab', await pg.evaluate("!!document.querySelector('[data-frontier-play]')")))
    await pg.evaluate("document.querySelector('[data-frontier-play]').click()"); await pg.wait_for_timeout(1500)
    R.append(('a game canvas opened', await pg.evaluate("document.querySelectorAll('canvas').length>0")))
    for k in range(40):
        await pg.keyboard.down('ArrowUp'); await pg.wait_for_timeout(25)
    await pg.keyboard.up('ArrowUp'); await pg.wait_for_timeout(200)
    await pg.screenshot(path='/tmp/frontier_play.png')
    R.append(('no page errors', not errs))
    for n, ok in R: print('PASS' if ok else 'FAIL', n)
    print(errs); await b.close(); raise SystemExit(0 if all(o for _, o in R) else 1)
asyncio.run(m())
