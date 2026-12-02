BLOCKSDS	?= /opt/blocksds/core
NAME		:= nr_jobsim
GAME_TITLE	:= Odd Jobs
GAME_SUBTITLE	:= Notareal Job Sim
GAME_AUTHOR	:= Notareal Dev Kit
BINDIRS		:= data
include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile

# DS-only header: every launcher boots it in plain DS mode (the mode tested in DeSmuME and melonDS)
NDSTOOL_ARGS	+= -uc 0
