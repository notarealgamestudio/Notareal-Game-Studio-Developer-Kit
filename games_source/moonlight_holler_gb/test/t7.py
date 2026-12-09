exec(open('brawl_run.py').read())
log=[]
def mk(name):
    def cb(ctx): log.append((name, mem(0xFF44)))
    return cb
for n in ["_brawler_frame", "_in_human", "_ai_think", "_core_step", "_gfx_fighters", "_gfx_hud", "_sound_music"]:
    a = SYM[n]
    pb.hook_register(a >> 16 if a > 0xFFFF else 0, a & 0xFFFF, mk(n), None)
tick(80); tap("a"); tick(20); tap("a"); tick(10); tap("a"); tick(200)
for k in range(5):
    log.clear(); tick(1); print(log)
