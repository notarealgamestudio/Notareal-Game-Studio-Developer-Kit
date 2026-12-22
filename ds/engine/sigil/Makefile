BLOCKSDS	?= /opt/blocksds/core
NAME		:= nr_sigil
GAME_TITLE	:= Memphis Sigil
GAME_SUBTITLE	:= Notareal Game Studios
GAME_AUTHOR	:= Notareal Dev Kit
BINDIRS		:= data
include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile
# DS-only header: every launcher boots it in plain DS mode (same as ICW)
NDSTOOL_ARGS	+= -uc 0
# Kit ARM7 (from ICW): sound + input over a polled shared-memory mailbox, no FIFO interrupts (DraStic drops them)
ARM7ELF		:= ../../arm7/arm7_minimal.elf
# rebuild the ROM when the shared ARM7 ELF changes (the stock rule does not list it as a prerequisite)
nr_sigil.nds: $(ARM7ELF)
