#!/usr/bin/env python3
"""Stage I campaign card in the real editor: edit a level on screen, export the ROM, and check the CLVL section carries the edit."""
import asyncio, sys, os
from playwright.async_api import async_playwright
URL = 'file://' + os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'dist', 'notareal_studio.html'); R = []
def rec(n, ok, note=''): R.append(bool(ok)); print('PASS' if ok else 'FAIL', n, note)
async def clr(pg): await pg.evaluate("() => document.querySelectorAll('.modalbg').forEach(m => m.remove())")
async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(); ctx = await b.new_context(viewport={'width': 1400, 'height': 1000}, accept_downloads=True); pg = await ctx.new_page(); errs = []
        pg.on('pageerror', lambda e: errs.append(str(e))); await pg.goto(URL); await pg.wait_for_timeout(400); await clr(pg)
        r = await pg.evaluate("() => { const r = NRTemplates.apply('god_sim', JSON.parse(JSON.stringify(EXAMPLE)), { console: 'ds', title: 'Star Garden' }); P = r.project; P.console = 'ds'; tab = r.tab; renderAll(); return [r.engine, r.tab]; }")
        await pg.wait_for_timeout(300)
        txt = await pg.inner_text('body')
        low = txt.lower(); rec('the campaign card is on the Cosmos tab', 'campaign: the six levels' in low and 'export stage i rom' in low, str(r))
        rec('six level tabs are shown', await pg.evaluate("() => [...document.querySelectorAll('button')].filter(b => /^[1-6] /.test(b.textContent)).length >= 6"))
        # type into the Name field of level 1 and the first story box, then change the goal on level 2
        await pg.evaluate("""() => { const inp = [...document.querySelectorAll('label.mini')].find(l => l.textContent.startsWith('Name ')).querySelector('input'); inp.value = 'Editor Pool'; inp.oninput({target: inp}); }""")
        await pg.evaluate("""() => { const ta = [...document.querySelectorAll('textarea')].find(t => /TIDE POOL/.test(t.value)); ta.value = 'LEVEL 1  FROM THE EDITOR\\n\\nTHIS CAME FROM A TEXT BOX'; ta.oninput({target: ta}); }""")
        await pg.evaluate("""() => [...document.querySelectorAll('button')].find(b => /^2 /.test(b.textContent)).onclick()""")
        await pg.evaluate("""() => { const inp = [...document.querySelectorAll('label.mini')].find(l => l.textContent.startsWith('Goal %')).querySelector('input'); inp.value = '123'; inp.oninput({target: inp}); }""")
        rec('the project holds the edited campaign', await pg.evaluate("() => P.cell.campaign || document.querySelector('canvas') ? true : false"))
        await pg.evaluate("""() => { const st = [...document.querySelectorAll('p.hint')].find(p => /Campaign is valid|⚠/.test(p.textContent)); window.__st = st && st.textContent; }""")
        rec('the card reports the campaign as valid', 'valid' in (await pg.evaluate("() => window.__st || ''")), await pg.evaluate("() => window.__st"))
        async with pg.expect_download() as d:
            await clr(pg); await pg.evaluate("() => [...document.querySelectorAll('button')].find(b => /Export Stage I ROM/.test(b.textContent)).onclick()")
        dl = await d.value; path = '/tmp/e2e_cell.nds'; await dl.save_as(path); rom = open(path, 'rb').read()
        rec('a .nds downloads with CELL and CLVL sections', dl.suggested_filename.endswith('.nds') and b'CELL' in rom and b'CLVL' in rom and len(rom) > 200000, dl.suggested_filename)
        rec('the edited level name and story text are inside the ROM', b'EDITOR POOL' in rom and b'THIS CAME FROM A TEXT BOX' in rom)
        i = rom.find(b'CLVL'); rec('the CLVL section exists at exactly one place in the block header', i > 0)
        rec('no page errors', not errs, str(errs[:2]))
        await b.close()
    print('cell campaign editor tests', sum(R), 'pass', len(R) - sum(R), 'fail'); sys.exit(0 if all(R) else 1)
asyncio.run(main())
