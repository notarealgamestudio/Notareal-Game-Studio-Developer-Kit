BLOCKSDS	?= /opt/blocksds/core
NAME		:= nr_moonlight3d
GAME_TITLE	:= Moonlight Holler DS
GAME_SUBTITLE	:= NOTAREAL Game Studio
GAME_AUTHOR	:= Notareal Dev Kit
BINDIRS		:= data
include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile
NDSTOOL_ARGS	+= -uc 0
ARM7ELF		:= ../../arm7/arm7_minimal.elf
# video capture build: `make -B DEFINES=-DNR_CAPTURE` (attract loop after 10 s idle, no debug overlays); see docs/HUD_AND_CAPTURE.md
