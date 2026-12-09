exec(open('brawl_run.py').read())
def ph(): return mem(SYM['_br_phase']), mem(SYM['_br_wait'])
tick(60); print("t", ph()); tap("a"); tick(10); print("s", ph()); tap("a"); tick(10); print("v", ph()); tap("a"); 
for k in range(12): tick(10); print(k, ph())
