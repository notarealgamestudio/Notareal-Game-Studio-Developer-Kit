import asyncio
from playwright.async_api import async_playwright
async def m():
  async with async_playwright() as p:
    b=await p.chromium.launch(); pg=await b.new_page(viewport={'width':1500,'height':1000}); errs=[]; R=[]
    pg.on('pageerror',lambda e:errs.append(str(e)))
    await pg.goto('file://'+__import__('os').path.join(__import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__))),'dist','notareal_studio.html')+''); await pg.wait_for_timeout(500)
    await pg.evaluate("dirty=false;useTemplate('kart_racing',{title:'Moon Cup'});P.console='snes';P.race=Object.assign({laps:3,rivals:3,rivalPct:92,top:3},P.race||{});P.race.laps=4;P.race.rivals=2;P.race.top=3.75;P.race.rivalPct=105;window.__dl=null;download=async(n,b)=>{if(String(n).endsWith('.sfc'))window.__dl=[n,Array.from(b)]};"); await pg.wait_for_timeout(200)
    R.append(('kart template lists the SNES Mode 7 kart', await pg.evaluate("NRTemplates.all().find(t=>t.id==='kart_racing').runs.includes('Super Nintendo (Mode 7 kart)')")))
    R.append(('SNES kart ROM is embedded', await pg.evaluate("typeof ROMS.snes_kart==='string' && ROMS.snes_kart.length>10000")))
    await pg.evaluate("exportKartSnes()"); await pg.wait_for_timeout(900)
    r=await pg.evaluate("window.__dl")
    R.append(('export produced a file', r is not None))
    if r:
        n,d=r
        R.append(('file named Moon_Cup.sfc', n=='Moon_Cup.sfc'))
        R.append(('512 KB ROM with 4 laps / class 3 / 2 rivals / skill 3', len(d)==524288 and d[0x8008]==4 and d[0x8009]==3 and d[0x800A]==2 and d[0x800B]==3))
        R.append(('title patched', bytes(d[0x8010:0x8018])==b'MOON CUP'))
        R.append(('the ROM still has its own NOTAREAL logo data', bytes(d[0x7FC0:0x7FD0]).startswith(b'NOTAREAL KART')))
    # circuit designer: draw on the canvas, export, find the drawn circuit in the ROM
    await pg.evaluate("window.__dl=null;P.arcade.cfg=P.arcade.cfg||{};const w=snesCircuitPanel(P.arcade);document.body.append(w);window.__w=w;")
    box=await pg.evaluate("(()=>{const r=__w.querySelector('canvas').getBoundingClientRect();return [r.left,r.top,r.width,r.height]})()")
    await pg.evaluate("window.scrollTo(0,0)")
    pts0=await pg.evaluate("P.arcade.cfg.snesCircuit.points.length")
    # drag point 1 (150,600 on a 1024 field) a little
    box=await pg.evaluate("(()=>{__w.querySelector('canvas').scrollIntoView();const r=__w.querySelector('canvas').getBoundingClientRect();return [r.left,r.top,r.width,r.height]})()")
    fx=lambda x:box[0]+x/1024*box[2]; fy=lambda y:box[1]+y/1024*box[3]
    ev="(a)=>{const c=__w.querySelector('canvas'),r=c.getBoundingClientRect(),mk=(t,x,y)=>c.dispatchEvent(new PointerEvent(t,{clientX:r.left+x/1024*r.width,clientY:r.top+y/1024*r.height,pointerId:1,bubbles:true}));c.setPointerCapture=()=>{};if(a=='drag'){mk('pointerdown',150,600);mk('pointermove',190,600);mk('pointerup',190,600)}else{c.dispatchEvent(new MouseEvent('dblclick',{clientX:r.left+300/1024*r.width,clientY:r.top+860/1024*r.height,bubbles:true}))}}"
    await pg.evaluate(ev,'drag')
    R.append(('dragging a point moves it', await pg.evaluate("Math.abs(P.arcade.cfg.snesCircuit.points[1][0]-190)<8")))
    await pg.evaluate(ev,'dbl')
    R.append(('double-click removes a point', await pg.evaluate("P.arcade.cfg.snesCircuit.points.length")==pts0-1))
    await pg.evaluate("__w.querySelector('[data-circuit-random]').click()"); await pg.wait_for_timeout(200)
    R.append(('random circuit is valid', await pg.evaluate("NRKartTrack.validate(P.arcade.cfg.snesCircuit).ok")))
    await pg.evaluate("P.arcade.cfg.snesCircuit=NRKartTrack.random(11);P.arcade.cfg.snesCircuit.colors={grass1:[10,200,40]}"); await pg.evaluate("exportKartSnes()"); await pg.wait_for_timeout(1500)
    r=await pg.evaluate("window.__dl"); ok=bool(r)
    if r:
        d=bytes(r[1]); exp=await pg.evaluate("Array.from(NRKartTrack.build(P.arcade.cfg.snesCircuit).map)")
        R.append(('exported ROM contains the drawn circuit map', d[0x8000+0x40+8+0:0x8000+0x40+8+1]!=b'' and bytes(exp) in d))
        R.append(('exported ROM keeps size and logo', len(d)==524288 and d[0x7FC0:0x7FD0].startswith(b'NOTAREAL KART')))
    else: R.append(('circuit export produced a file', False))
    R.append(('no page errors '+str(errs), not errs))
    for k,v in R: print(('PASS ' if v else 'FAIL ')+k)
    await b.close(); raise SystemExit(0 if all(v for _,v in R) else 1)
asyncio.run(m())
