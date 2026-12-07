BUILD_DIR=build
LIBDRAGON_PREVIEW = 2
include $(N64_INST)/include/n64.mk
N64_TOOLFLAGS += --size 4M
N64_ROM_ELFCOMPRESS := 0
N64_ROM_SAVETYPE = eeprom4k
N64_CFLAGS += $(BM_DEFS) -Wno-misleading-indentation -Wno-unused-variable -Wno-unused-function -Wno-error -std=gnu99 -O2
NOTAREAL_KIT ?= $(if $(wildcard $(abspath $(CURDIR)/../../../../n64)/notareal.mk),$(abspath $(CURDIR)/../../../../n64),/home/claude/notareal-kit/n64)
all: nr_store64.z64
include $(NOTAREAL_KIT)/notareal.mk
# music: instrument WAVs (tools/gen_store_music.py) are copied into the ROM filesystem and mixed by the CPU (no RSP)
MUS_WAVS := $(wildcard assets/mus_*.wav)
MUS_COPY := $(patsubst assets/%.wav,filesystem/%.wav,$(MUS_WAVS))
filesystem/mus_%.wav: assets/mus_%.wav
	@mkdir -p $(dir $@)
	cp $< $@
$(BUILD_DIR)/nr_store64.dfs: filesystem/nr_logo.sprite $(MUS_COPY)
$(BUILD_DIR)/nr_store64.elf: $(BUILD_DIR)/hal_n64.o $(NOTAREAL_OBJS)
nr_store64.z64: N64_ROM_TITLE="CONVENIENCE STORE 64"
nr_store64.z64: N64_ROM_HEADER=$(NOTAREAL_KIT)/ipl3_notareal.z64
nr_store64.z64: $(BUILD_DIR)/nr_store64.dfs
clean:
	rm -rf $(BUILD_DIR) filesystem nr_store64.z64
