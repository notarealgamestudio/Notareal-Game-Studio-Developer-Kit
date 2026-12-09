exec(open('brawl_run.py').read())
def ph(): return mem(SYM['_br_phase'])
tick(90)
# quick fight then quit via pause
tap("a"); tick(10); tap("a"); tick(10); tap("a")
while ph() != 4: tick(1)
tick(60); tap("start"); tick(5); tap("select"); tick(120); shot("town")
print("section", mem(SYM['_forge_section']), "LCDC", hex(mem(0xFF40)), "IE", hex(mem(0xFFFF)), "STAT", hex(mem(0xFF41)))
import os; os._exit(0)
