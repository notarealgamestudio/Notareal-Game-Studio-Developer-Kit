BLOCKSDS ?= /opt/blocksds/core
NAME      := nr_mon
GAME_TITLE := Hollow Chorus
GAME_SUBTITLE := A monster-collection RPG
GAME_AUTHOR := Notareal Dev Kit

SOURCEDIRS := source ../source
CFLAGS += -DHAL_3D_BATTLE=1 -DHAL_BOTTOM=1
INCLUDEDIRS := ../source
include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile
NDSTOOL_ARGS += -uc 0
ARM7ELF := ../../arm7/arm7_minimal.elf
