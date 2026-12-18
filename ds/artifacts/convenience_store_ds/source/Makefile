BLOCKSDS	?= /opt/blocksds/core
NAME		:= nr_storeds
GAME_TITLE	:= Convenience Store DS
GAME_SUBTITLE	:= Notareal Game Studios
GAME_AUTHOR	:= Notareal Dev Kit
include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile
# DS-only header so every launcher boots it in plain DS mode (same as ICW and Somari Maker)
NDSTOOL_ARGS	+= -uc 0
# Kit ARM7 (from ICW): sound + touch/X/Y input over a polled shared-memory mailbox, no FIFO interrupts
ARM7ELF		:= ../../arm7/arm7_minimal.elf

CFLAGS += -marm
