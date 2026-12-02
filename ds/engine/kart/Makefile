BLOCKSDS	?= /opt/blocksds/core
NAME		:= nr_kart
GAME_TITLE	:= Wreck Road
GAME_SUBTITLE	:= Notareal Kart Combat
GAME_AUTHOR	:= Notareal Dev Kit
BINDIRS		:= data
include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile

# DS-only header: every launcher boots it in plain DS mode (the mode tested in DeSmuME and melonDS)
NDSTOOL_ARGS	+= -uc 0
