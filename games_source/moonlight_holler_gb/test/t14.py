exec(open('brawl_run.py').read())
def ph(): return mem(SYM['_br_phase'])
tick(90); pb.memory[SYM['_br_auto']] = 4
tap("a"); tick(10); tap("right"); tap("right"); tap("right"); tap("a"); tick(20); shot("vs")
n = 0; k = 0
saw = set()
while n < 16 and k < 20000:
    tick(2); k += 2
    if ph() != 4: continue
    a, b = fighter(0), fighter(1)
    tag = None
    if mem(SYM['_pj']+5) or mem(SYM['_pj']+12+5): tag = "proj"
    if mem(SYM['_br_flash']): tag = "super"
    if a['st'] == 8 or b['st'] == 8: tag = "dizzy"
    if a['st'] == 5 or b['st'] == 5: tag = "block"
    if a['st'] == 6 or b['st'] == 6: tag = "fall"
    if a['combo'] > 2 or b['combo'] > 2: tag = "combo"
    if tag and (tag not in saw or k % 900 == 0):
        saw.add(tag); shot(f"g{n}_{tag}"); n += 1
print(saw, k)
