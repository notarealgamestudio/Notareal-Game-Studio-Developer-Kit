BLOCKSDS	?= /opt/blocksds/core
NAME		:= icw
GAME_TITLE	:= ICW Indie Promotion
GAME_SUBTITLE	:= International Champions Wrestling
GAME_AUTHOR	:= Notareal Dev Kit
BINDIRS		:= data
include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile

# DS-only header: every launcher boots it in plain DS mode (the mode tested in DeSmuME and melonDS)
NDSTOOL_ARGS	+= -uc 0

# The shared ARM7 (ds/engine/arm7): sound + input over a polled shared-memory mailbox instead of libnds
# FIFO messages. Build it on demand so the ROM links against a current ARM7.
ARM7ELF		:= ../engine/arm7/arm7_minimal.elf
$(ARM7ELF):
	$(MAKE) -C ../engine/arm7 minimal
icw.nds: $(ARM7ELF)
