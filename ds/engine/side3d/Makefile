BLOCKSDS	?= /opt/blocksds/core
NAME		:= nr_side3d
GAME_TITLE	:= Block Avenue
GAME_SUBTITLE	:= Notareal Side 3D
GAME_AUTHOR	:= Notareal Dev Kit
BINDIRS		:= data
include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile

# DS-only header: every launcher boots it in plain DS mode
NDSTOOL_ARGS	+= -uc 0

# The shared ARM7 (../../arm7): sound + input over a polled shared-memory mailbox
ARM7ELF		:= ../../arm7/arm7_minimal.elf
