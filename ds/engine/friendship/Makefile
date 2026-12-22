BLOCKSDS	?= /opt/blocksds/core
NAME		:= nr_friendship
GAME_TITLE	:= Friendship Bracelets
GAME_SUBTITLE	:= Notareal Game Studio
GAME_AUTHOR	:= Notareal Dev Kit
BINDIRS		:= data
include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile

# DS-only header: every launcher boots it in plain DS mode (the mode tested in DeSmuME and melonDS)
NDSTOOL_ARGS	+= -uc 0

# The shared ARM7 (ds/engine/arm7): sound + input over a polled shared-memory mailbox instead of libnds
# FIFO messages. Build it on demand so the ROM links against a current ARM7.
ARM7ELF		:= ../arm7/arm7_minimal.elf
$(ARM7ELF):
	$(MAKE) -C ../arm7 minimal
nr_friendship.nds: $(ARM7ELF)
