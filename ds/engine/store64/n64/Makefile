BUILD_DIR=build
LIBDRAGON_PREVIEW = 2
include $(N64_INST)/include/n64.mk
N64_TOOLFLAGS += --size 4M
N64_ROM_ELFCOMPRESS := 0
N64_CFLAGS += -DLIBDRAGON_PROFILE=0 -I$(CURDIR)/libpatch $(BM_DEFS) -Wno-misleading-indentation -Wno-unused-variable -Wno-unused-function -Wno-error -std=gnu99 -O2
NOTAREAL_KIT ?= $(if $(wildcard $(abspath $(CURDIR)/../../../../n64)/notareal.mk),$(abspath $(CURDIR)/../../../../n64),/home/claude/notareal-kit/n64)
all: nr_store64.z64
include $(NOTAREAL_KIT)/notareal.mk
MUS_WAVS := $(wildcard assets/mus_*.wav)
MUS_W64 := $(patsubst assets/%.wav,filesystem/%.wav64,$(MUS_WAVS))
LOOPED := tanpura flute pad chip_square chip_tri
filesystem/mus_%.wav64: assets/mus_%.wav
	@mkdir -p $(dir $@)
	$(N64_AUDIOCONV) --wav-mono --wav-compress 0 $(if $(filter $*,$(LOOPED)),--wav-loop true) -o filesystem $<
$(BUILD_DIR)/nr_store64.dfs: filesystem/nr_logo.sprite $(MUS_W64)
$(BUILD_DIR)/nr_store64.elf: $(BUILD_DIR)/hal_n64.o $(BUILD_DIR)/mixer.o $(BUILD_DIR)/samplebuffer.o $(NOTAREAL_OBJS)
# libdragon's stock mixer is built with profiler hooks (EMUX opcodes) that the mupen/ParaLLEl cores treat as reserved instructions (crash).  These two files are
# libdragon's own sources rebuilt with LIBDRAGON_PROFILE=0; they replace the library members at link time.
$(BUILD_DIR)/mixer.o: libpatch/mixer.c
	@mkdir -p $(dir $@)
	$(CC) $(N64_CFLAGS) -c -o $@ $<
$(BUILD_DIR)/samplebuffer.o: libpatch/samplebuffer.c
	@mkdir -p $(dir $@)
	$(CC) $(N64_CFLAGS) -c -o $@ $<
nr_store64.z64: N64_ROM_TITLE="CONVENIENCE STORE 64"
nr_store64.z64: N64_ROM_HEADER=$(NOTAREAL_KIT)/ipl3_notareal.z64
nr_store64.z64: $(BUILD_DIR)/nr_store64.dfs
clean:
	rm -rf $(BUILD_DIR) filesystem nr_store64.z64
