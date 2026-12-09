exec(open('brawl_run.py').read())
def ph(): return mem(SYM['_br_phase'])
tick(90); pb.memory[SYM['_br_auto']] = 3
tap("down"); tap("a"); tick(10); tap("a"); tick(10); tap("right"); tap("a"); tick(5); tap("a")
for k in range(80):
    tick(30)
    a, b = fighter(0), fighter(1)
    print(ph(), mem(SYM['_br_wait']), a['kind'], a['x'], a['y'], a['st'], a['mv'], a['hp'], '|', b['kind'], b['x'], b['y'], b['st'], b['mv'], b['hp'], 'hs', mem(SYM['_br_hitstop']), mem(SYM['_br_flash']))
