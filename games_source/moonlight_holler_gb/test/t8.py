exec(open('brawl_run.py').read())
log=[]
def mk(name):
    def cb(ctx): log.append((name, mem(0xFF44)))
    return cb
for n in ["_brawler_frame", "_gfx_fighters", "_br_vcopy", "_sound_music"]:
    a = SYM[n]
    pb.hook_register(a >> 16 if a > 0xFFFF else 0, a & 0xFFFF, mk(n), None)
tick(80); tap("a"); tick(20); tap("a"); tick(10); tap("a"); tick(200)
for k in range(60):
    log.clear(); tick(1)
    if any(l[0]=="_br_vcopy" for l in log): print(log)
