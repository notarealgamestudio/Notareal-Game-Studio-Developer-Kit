BUILD_DIR=build
LIBDRAGON_PREVIEW = 2
include $(N64_INST)/include/n64.mk
N64_TOOLFLAGS += --size 4M
N64_ROM_SAVETYPE = eeprom4k
N64_ROM_ELFCOMPRESS := 0
# CR_MODE=cpu (default): software renderer, runs on any emulator/plugin. CR_MODE=rdp: hardware RSP/RDP renderer (real console or accurate RSP+RDP plugin).
CR_MODE ?= cpu
ifeq ($(CR_MODE),rdp)
N64_CFLAGS += -DCR_RDP
endif
N64_CFLAGS += -Wno-misleading-indentation -Wno-unused-variable -Wno-unused-function -Wno-error -std=gnu99 -O2
NOTAREAL_KIT ?= $(abspath ../../../n64)
all: nr_cruise64.z64
include $(NOTAREAL_KIT)/notareal.mk
MUS_WAVS := $(wildcard assets/mus_*.wav)
MUS_COPY := $(patsubst assets/%.wav,filesystem/%.wav,$(MUS_WAVS))
filesystem/mus_%.wav: assets/mus_%.wav
	@mkdir -p $(dir $@)
	cp $< $@
$(BUILD_DIR)/nr_cruise64.dfs: filesystem/nr_logo.sprite $(MUS_COPY)
$(BUILD_DIR)/nr_cruise64.elf: $(BUILD_DIR)/source/main.o $(BUILD_DIR)/source/nrg_data.o $(NOTAREAL_OBJS)
nr_cruise64.z64: N64_ROM_TITLE="NOTAREAL CRUISE 64"
nr_cruise64.z64: $(BUILD_DIR)/nr_cruise64.dfs
clean:
	rm -rf $(BUILD_DIR) filesystem nr_cruise64.z64
