BLOCKSDS	?= /opt/blocksds/core
NAME		:= icw
GAME_TITLE	:= ICW Indie Promotion
GAME_SUBTITLE	:= International Champions Wrestling
GAME_AUTHOR	:= Notareal Dev Kit
BINDIRS		:= data
include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile

# menu_0.bin (old 16-bit menu screen; main.c draws menu_0p.bin) and face_thief.bin are not referenced by any source.
# Keep them out of the ROM so their 104 KB of EWRAM goes to the match presentation.
OBJS_ASSETS := $(filter-out $(BUILDDIR)/data/menu_0.bin.o $(BUILDDIR)/data/face_thief.bin.o,$(OBJS_ASSETS))
OBJS := $(filter-out $(BUILDDIR)/data/menu_0.bin.o $(BUILDDIR)/data/face_thief.bin.o,$(OBJS))

# DS-only header: every launcher boots it in plain DS mode (the mode tested in DeSmuME and melonDS)
NDSTOOL_ARGS	+= -uc 0

# The shared ARM7 (ds/engine/arm7): sound + input over a polled shared-memory mailbox instead of libnds
# FIFO messages. Build it on demand so the ROM links against a current ARM7.
ARM7ELF		:= ../engine/arm7/arm7_minimal.elf
$(ARM7ELF):
	$(MAKE) -C ../engine/arm7 minimal
icw.nds: $(ARM7ELF)
