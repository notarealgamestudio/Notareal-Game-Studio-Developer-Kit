BUILD_DIR=build
LIBDRAGON_PREVIEW = 2
include $(N64_INST)/include/n64.mk
N64_TOOLFLAGS += --size 2M
N64_ROM_ELFCOMPRESS := 0
N64_CFLAGS += $(BM_DEFS) -Wno-misleading-indentation -Wno-unused-variable -Wno-unused-function -Wno-error -std=gnu99 -O2
NOTAREAL_KIT ?= $(abspath $(CURDIR)/../../../../n64)
all: nr_fbtest.z64
include $(NOTAREAL_KIT)/notareal.mk
$(BUILD_DIR)/nr_fbtest.dfs: filesystem/nr_logo.sprite
$(BUILD_DIR)/nr_fbtest.elf: $(BUILD_DIR)/fbtest.o $(NOTAREAL_OBJS)
nr_fbtest.z64: N64_ROM_TITLE="NR FB TEST"
nr_fbtest.z64: N64_ROM_HEADER=$(NOTAREAL_KIT)/ipl3_notareal.z64
nr_fbtest.z64: $(BUILD_DIR)/nr_fbtest.dfs
clean:
	rm -rf $(BUILD_DIR) filesystem nr_fbtest.z64
