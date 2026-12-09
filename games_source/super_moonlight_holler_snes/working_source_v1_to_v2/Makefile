ifeq ($(strip $(PVSNESLIB_HOME)),)
PVSNESLIB_HOME ?= $(HOME)/tc/snes/pvsneslib
export PVSNESLIB_HOME
endif
export ROMNAME := supermoonlight
export ROMTITLE := SUPER MOONLIGHT HOLLR
export CARTRIDGETYPE := 02
export SRAMSIZE := 06
export ROMSIZE := 0C
export ROMBANKS := 64
export FASTROM := 1
include ${PVSNESLIB_HOME}/devkitsnes/snes_rules
.PHONY: all
all: buildWithSummary
buildActual: $(OBJS) $(ROMNAME).sfc
clean: cleanBuildRes cleanRom cleanGfx

# every C file uses the generated ids (items, texts, areas): rebuild them all when the data changes
$(OBJS): src/gen.h src/game.h src/eng.h
