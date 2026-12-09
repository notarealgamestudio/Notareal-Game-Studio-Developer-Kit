import sys
sys.path.insert(0, "/home/claude/tc/snes")
from snesrun import Snes
import symtab


class Game:
    def __init__(self, rom="/home/claude/goodwill/game/goodwill.sfc"):
        self.s = Snes(rom)
        self.sym = symtab.load(rom.replace(".sfc", ".sym"))

    def w(self, name, i=0):
        a = symtab.wram_off(self.sym[name]) + i * 2
        m = self.s.wram
        return m[a] | m[a + 1] << 8

    def b(self, name, i=0):
        return self.s.wram[symtab.wram_off(self.sym[name]) + i]

    def setw(self, name, v, i=0):
        a = symtab.wram_off(self.sym[name]) + i * 2
        self.s.wram[a] = v & 0xFF
        self.s.wram[a + 1] = v >> 8
