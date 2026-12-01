import asyncio, os, random
from playwright.async_api import async_playwright
HERE = os.path.dirname(os.path.abspath(__file__)); BUNDLE = 'file://' + os.path.join(os.path.dirname(HERE), 'dist', 'notareal_studio.html')
async def m():
  random.seed(3); rom = bytearray(random.randrange(256) for _ in range(32768))
  art = bytearray(32 * 16)
  for t in range(16):
    for y in range(8):
      art[t*32+y*2] = 0xF0 if (t+y) % 2 else 0x3C; art[t*32+y*2+1] = 0x0F; art[t*32+16+y*2] = 0x00; art[t*32+17+y*2] = 0x00
  rom[0x2000:0x2000+len(art)] = art; fp = '/tmp/tb_test.sfc'; open(fp, 'wb').write(rom)
  async with async_playwright() as p:
    b = await p.chromium.launch(); pg = await b.new_page(viewport={'width': 1500, 'height': 1100}); errs = []; R = []
    pg.on('pageerror', lambda e: errs.append(str(e)))
    await pg.goto(BUNDLE); await pg.wait_for_timeout(500)
    await pg.evaluate("dirty=false;useTemplate('kart_racing',{title:'TB'});P.console='snes';tab='paint';renderAll()"); await pg.wait_for_timeout(300)
    await pg.evaluate("document.querySelector('[data-tbr]').open=true")
    await pg.set_input_files('[data-tbr] input[type=file]', fp); await pg.wait_for_timeout(300)
    R.append(('file opens and info shows the name', 'tb_test.sfc' in await pg.inner_text('[data-tbr-info]')))
    await pg.click('[data-tbr-scan]'); await pg.wait_for_timeout(300)
    R.append(('scan offers offsets', await pg.evaluate("document.querySelectorAll('[data-tbr] .row button').length>8")))
    await pg.fill('[data-tbr-offset]', '8192'); await pg.dispatch_event('[data-tbr-offset]', 'change'); await pg.wait_for_timeout(200)
    R.append(('offset moves the view', '0x2000' in await pg.inner_text('[data-tbr-info]')))
    await pg.select_option('[data-tbr-format]', '4bpp-gba'); await pg.wait_for_timeout(100)
    R.append(('format changes the view', 'GBA' in await pg.inner_text('[data-tbr-info]')))
    await pg.select_option('[data-tbr-format]', '4bpp-snes')
    await pg.click('[data-tbr-send]'); await pg.wait_for_timeout(400)
    R.append(('sent picture is a Paint item with the ROM pixels', await pg.evaluate("(()=>{const l=NRPaint.items(P);return l.length===1&&NRPaint.decode(l[0].doc).px.some(v=>v>0)})()")))
    R.append(('Joy sees the open file', await pg.evaluate("(async()=>{const r=await NRTools.run('tiles_scan',{format:'4bpp-snes'});return !!(r&&r.ok&&r.msg.includes('tb_test.sfc'))})()")))
    R.append(('no page errors', not errs))
    for n, ok in R: print('PASS' if ok else 'FAIL', n)
    print(errs); await b.close(); raise SystemExit(0 if all(o for _, o in R) else 1)
asyncio.run(m())
