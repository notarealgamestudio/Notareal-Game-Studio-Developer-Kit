import sys,base64,json
from playwright.sync_api import sync_playwright
# usage: tplbuild.py console:template ...
jobs=[a.split(':') for a in sys.argv[1:]]
with sync_playwright() as p:
    b=p.chromium.launch(args=['--enable-unsafe-swiftshader','--use-gl=swiftshader'])
    for con,tid in jobs:
        pg=b.new_page(viewport={'width':1100,'height':800}); logs=[]
        pg.on('pageerror',lambda e:logs.append('ERR '+str(e)[:120])); pg.on('dialog',lambda d:d.dismiss())
        pg.goto('http://127.0.0.1:8791/'); pg.wait_for_function('typeof exportRom==="function" && typeof NRTemplates!=="undefined"',timeout=60000)
        try:
            r=pg.evaluate('''async ([con,tid])=>{ lastBuild=null; const base=tplBase(); const r=NRTemplates.apply(tid,base,{theme:'forest',levels:3,seed:7,console:con,title:tid}); applyResult(r); if(P) P.console=con; try{await exportRom();}catch(e){return 'EXPORT ERR '+e.message} await new Promise(r=>setTimeout(r,1500)); return lastBuild?{name:lastBuild.name,n:lastBuild.bytes.length,b64:bytesToB64(lastBuild.bytes)}:'no build'}''',[con,tid])
        except Exception as e: r='JS ERR '+str(e)[:150]
        if isinstance(r,dict):
            open(f'/tmp/ts/tb_{con}_{tid}.{r["name"].split(".")[-1]}','wb').write(base64.b64decode(r['b64'])); print('BUILT',con,tid,r['name'],r['n'],flush=True)
        else: print('FAIL',con,tid,r,logs[-2:],flush=True)
        pg.close()
