exec(open('brawl_run.py').read())
def ph(): return mem(SYM['_br_phase']), mem(SYM['_br_frame'])
for k in range(8): tick(15); print(k, ph())
