exec(open('brawl_run.py').read())
tick(60); tap("a"); tick(10); tap("a"); tick(10); tap("a"); tick(100)
f0 = mem(SYM['_br_frame']); tick(120); f1 = mem(SYM['_br_frame'])
print("game frames per 120 ticks:", (f1 - f0) % 256)
