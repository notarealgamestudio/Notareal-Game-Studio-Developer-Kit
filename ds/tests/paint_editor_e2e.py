import asyncio, os
from playwright.async_api import async_playwright
HERE = os.path.dirname(os.path.abspath(__file__)); BUNDLE = 'file://' + os.path.join(os.path.dirname(HERE), 'dist', 'notareal_studio.html')
async def m():
  async with async_playwright() as p:
    b = await p.chromium.launch(); pg = await b.new_page(viewport={'width': 1500, 'height': 1100}); errs = []; R = []
    pg.on('pageerror', lambda e: errs.append(str(e)))
    await pg.goto(BUNDLE); await pg.wait_for_timeout(500)
    await pg.evaluate("dirty=false;useTemplate('kart_racing',{title:'Paint Test'});P.console='snes';tab='paint';renderAll()"); await pg.wait_for_timeout(300)
    R.append(('Paint studio tab exists in the nav', await pg.evaluate("!!document.querySelector('[data-tab=paint]')")))
    # new 16x16 snes sprite
    await pg.evaluate("document.querySelector('[data-paint-w]').value=16;document.querySelector('[data-paint-h]').value=16;document.querySelector('[data-paint-name]').value='Hero';document.querySelector('[data-paint-new]').click()"); await pg.wait_for_timeout(300)
    R.append(('new picture is kept in the project', await pg.evaluate("NRPaint.items(P).length===1 && NRPaint.items(P)[0].profile==='snes'")))
    box = await pg.evaluate("(()=>{const c=document.querySelector('[data-paint-canvas]');c.scrollIntoView();const r=c.getBoundingClientRect();return [r.left,r.top,r.width,r.height]})()")
    cx = lambda x: box[0] + (x + .5) / 16 * box[2]; cy = lambda y: box[1] + (y + .5) / 16 * box[3]
    await pg.click('[data-paint-swatch="5"]'); await pg.wait_for_timeout(100)
    box = await pg.evaluate("(()=>{const c=document.querySelector('[data-paint-canvas]');c.scrollIntoView();const r=c.getBoundingClientRect();return [r.left,r.top,r.width,r.height]})()")
    await pg.mouse.move(cx(2), cy(2)); await pg.mouse.down(); await pg.mouse.move(cx(8), cy(2), steps=4); await pg.mouse.up(); await pg.wait_for_timeout(100)
    px = await pg.evaluate("Array.from(NRPaint.decode(NRPaint.items(P)[0].doc).px)")
    R.append(('dragging with the pencil draws a line in the chosen colour', all(px[2 * 16 + x] == 5 for x in range(2, 9))))
    await pg.click('[data-paint-tool=fill]'); await pg.wait_for_timeout(100)
    box = await pg.evaluate("(()=>{const c=document.querySelector('[data-paint-canvas]');const r=c.getBoundingClientRect();return [r.left,r.top,r.width,r.height]})()")
    await pg.mouse.click(box[0] + 12.5 / 16 * box[2], box[1] + 12.5 / 16 * box[3]); await pg.wait_for_timeout(100)
    px = await pg.evaluate("Array.from(NRPaint.decode(NRPaint.items(P)[0].doc).px)")
    R.append(('bucket fill floods the open area but not the line', px[12 * 16 + 12] == 5 and px[2 * 16 + 4] == 5 and px[10 * 16 + 1] == 5))
    await pg.click('[data-paint-undo]'); await pg.wait_for_timeout(100)
    px = await pg.evaluate("Array.from(NRPaint.decode(NRPaint.items(P)[0].doc).px)")
    R.append(('undo takes the fill back', px[12 * 16 + 12] == 0 and px[2 * 16 + 4] == 5))
    # the rules are enforced: a 30 wide picture on SNES is flagged
    await pg.evaluate("document.querySelector('[data-paint-w]').value=30;document.querySelector('[data-paint-h]').value=30;document.querySelector('[data-paint-name]').value='Odd';document.querySelector('[data-paint-new]').click()"); await pg.wait_for_timeout(200)
    R.append(('a 30x30 SNES picture is flagged in plain words', 'multiple of 8' in await pg.evaluate("document.getElementById('paintInfo').innerText")))
    # N64 profile: non power of two texture
    await pg.evaluate("PNT.newProfile='n64';renderAll()"); await pg.wait_for_timeout(200)
    await pg.evaluate("document.querySelector('[data-paint-w]').value=48;document.querySelector('[data-paint-h]').value=48;document.querySelector('[data-paint-name]').value='Tex';document.querySelector('[data-paint-new]').click()"); await pg.wait_for_timeout(200)
    R.append(('an N64 48x48 texture is flagged (power of two)', 'power of two' in await pg.evaluate("document.getElementById('paintInfo').innerText")))
    # use as prop goes into the asset library
    await pg.evaluate("PNT.id=NRPaint.items(P)[0].id;PNT.hist=null;renderAll()"); await pg.wait_for_timeout(200)
    await pg.click('[data-paint-use=prop]'); await pg.wait_for_timeout(200)
    R.append(('Use as prop adds a PNG to the asset library', await pg.evaluate("P.assets.imports.prop.length===1 && P.assets.imports.prop[0].image.startsWith('data:image/png') && P.assets.props.length===1")))
    # Joy tool through the page
    r = await pg.evaluate("(async()=>{const x=await NRTools.run('paint_text',{name:'Gem',kind:'prop',rows:['.RR.','RYYR','RYYR','.RR.','....','....','....','....'],legend:{R:'#ff0000',Y:'#ffff00'}},{P:()=>P,hooks:{markDirty(){dirty=true}}});return !!x.ok&&NRPaint.getItem(P,'Gem')!==null})()")
    R.append(('Joy can draw a picture from text in the page', r))
    R.append(('picture survives save and reload of the project JSON', await pg.evaluate("(()=>{const q=JSON.parse(JSON.stringify(P));return NRPaint.decode(q.paint.items[0].doc).w>0})()")))
    R.append(('no page errors ' + str(errs), not errs))
    for k, v in R: print(('PASS ' if v else 'FAIL ') + k)
    await b.close(); raise SystemExit(0 if all(v for _, v in R) else 1)
asyncio.run(m())
