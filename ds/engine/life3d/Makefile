BLOCKSDS	?= /opt/blocksds/core
NAME		:= nr_life3d
GAME_TITLE	:= Tiny Town
GAME_SUBTITLE	:= Notareal 3D Town
GAME_AUTHOR	:= Notareal Dev Kit
BINDIRS		:= data
include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile

# DS-only header: every launcher boots it in plain DS mode
NDSTOOL_ARGS	+= -uc 0

# Our own ARM7 (../arm7): sound + input over a polled shared-memory mailbox instead of libnds FIFO messages
ARM7ELF		:= ../../arm7/arm7_minimal.elf
