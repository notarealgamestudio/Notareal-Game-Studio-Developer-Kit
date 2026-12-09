exec(open('brawl_run.py').read())
def ph(): return mem(SYM['_br_phase'])
pb.memory[SYM['_br_auto']] = 3
tick(90); tap("down"); tap("a"); tick(10); tap("a"); tick(10); tap("a"); tick(5); tap("a")
while ph() != 4: tick(1)
for k in range(40):
    tick(10)
    a = fighter(0); b = BF
    print(a['x'], a['st'], a['mv'], 'dir', mem(b+29), 'cmd', mem(b+30), 'pad', mem(b+31), '|', fighter(1)['x'], fighter(1)['st'], fighter(1)['mv'], fighter(1)['hp'])
