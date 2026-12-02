# Boots ROMs built by template_rom_build.py in the built-in player (needs launcher on port 8791) and saves page screenshots; read them with tesseract.
# Lessons: pass the real extension (.nds/.z64/.sfc ...) and UN-gzipped bytes (the studio bundle stores ROMs gzipped), or the core shows its own menu.
import sys,base64
from playwright.sync_api import sync_playwright
keys=sys.argv[1:]; PATHS={}
EXT={'nds':'.nds','snes':'.sfc','n64':'.z64','psx':'.exe','gba':'.gba','nes':'.nes','gb':'.gb'}
sysmap=lambda k:('nds' if 1 else 'snes' if k.startswith('snes') else 'nds' if k.startswith('ds') or k=='mon_nds' else 'n64' if 'n64' in k else 'psx' if 'psx' in k else 'gba' if k in('mon_gba','mini_gba') else 'nes' if k=='mini_nes' else 'gb')
with sync_playwright() as p:
    b=p.chromium.launch(args=['--enable-unsafe-swiftshader','--use-gl=swiftshader'])
    for k in keys:
        try:
            pg=b.new_page(viewport={'width':1000,'height':800}); pg.goto('http://127.0.0.1:8791/'); pg.wait_for_function('typeof emuOpen==="function"',timeout=60000)
            s=sysmap(k); opt='{core:"parallel_n64"}' if s=='n64' else 'undefined'
            pg.evaluate('async ([k,s,EXT,d])=>{const b=Uint8Array.from(atob(d),c=>c.charCodeAt(0));await emuOpen(b,k+EXT[s],s,%s)}'%opt,[k,s,EXT,base64.b64encode(open('/tmp/ts/tb_ds_%s.nds'%k,'rb').read()).decode()])
            fr=1000 if s in('n64','psx') else 600
            pg.evaluate('emuCmd("wait",{frames:%d})'%(fr//2)); 
            pg.evaluate('emuCmd("wait",{frames:%d})'%(fr//2))
            pg.screenshot(path='/tmp/ts/tbs_%s.png'%k); print('ok',k,s,flush=True)
        except Exception as e: print('ERR',k,str(e)[:80],flush=True)
        finally:
            try: pg.close()
            except: pass
