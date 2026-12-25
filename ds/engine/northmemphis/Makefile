BLOCKSDS	?= /opt/blocksds/core
NAME		:= nr_northmemphis
GAME_TITLE	:= Memphis Sigil
GAME_SUBTITLE	:= North Memphis
GAME_AUTHOR	:= Notareal Dev Kit
BINDIRS		:= data
include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile

# DS-only header: every launcher boots it in plain DS mode (the mode tested in DeSmuME and melonDS)
NDSTOOL_ARGS	+= -uc 0

# The shared ARM7 (ds/arm7, the same one the music ROM uses): sound + input + microphone capture over a
# polled shared-memory mailbox instead of libnds FIFO messages. The Crypt Studio vocal takes need its mic.
ARM7ELF		:= ../../arm7/arm7_minimal.elf
$(ARM7ELF):
	$(MAKE) -C ../arm7 minimal
icw.nds: $(ARM7ELF)
