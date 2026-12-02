BUILD_DIR=build
LIBDRAGON_PREVIEW = 2
include $(N64_INST)/include/n64.mk
N64_TOOLFLAGS += --size 4M
N64_ROM_SAVETYPE = eeprom4k
N64_ROM_ELFCOMPRESS := 0
N64_CFLAGS += -Wno-misleading-indentation -Wno-unused-variable -Wno-unused-function -Wno-error -std=gnu99 -O2
NOTAREAL_KIT ?= $(abspath ../../../n64)
all: nr_wrestling64.z64
include $(NOTAREAL_KIT)/notareal.mk
$(BUILD_DIR)/nr_wrestling64.dfs: filesystem/nr_logo.sprite
$(BUILD_DIR)/nr_wrestling64.elf: $(BUILD_DIR)/source/main.o $(BUILD_DIR)/source/match.o $(BUILD_DIR)/source/fig.o $(BUILD_DIR)/source/akim.o $(BUILD_DIR)/source/assets.o $(BUILD_DIR)/source/nrg_data.o $(NOTAREAL_OBJS)
nr_wrestling64.z64: N64_ROM_TITLE="NOTAREAL WRESTLING 64"
nr_wrestling64.z64: $(BUILD_DIR)/nr_wrestling64.dfs
clean:
	rm -rf $(BUILD_DIR) filesystem nr_wrestling64.z64
