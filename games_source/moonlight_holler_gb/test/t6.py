exec(open('brawl_run.py').read())
log=[]
def mk(name):
    def cb(ctx): log.append((name, mem(0xFF44), mem(SYM['_br_frame'])))
    return cb
for n in ["_gfx_fighter_at", "_sound_music", "_brawler_frame", "_bk_vram", "_bk_copy", "_set_data"]:
    a = SYM[n]
    if a > 0xFFFF:
        pb.hook_register(a >> 16, a & 0xFFFF, mk(n), None)
    else:
        pb.hook_register(0, a, mk(n), None)
tick(100); log.clear(); tick(3)
for l in log: print(l)
print("KEY1", hex(mem(0xFF4D)))
