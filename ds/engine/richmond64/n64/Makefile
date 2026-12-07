BUILD_DIR=build
LIBDRAGON_PREVIEW = 2
include $(N64_INST)/include/n64.mk
N64_TOOLFLAGS += --size 2M
N64_ROM_ELFCOMPRESS := 0
N64_ROM_SAVETYPE = eeprom4k
N64_CFLAGS += $(RICH_DEFS) -Wno-misleading-indentation -Wno-unused-variable -Wno-unused-function -Wno-unused-but-set-variable -Wno-error -std=gnu99 -O2
NOTAREAL_KIT ?= $(if $(wildcard $(abspath $(CURDIR)/../../../../n64)/notareal.mk),$(abspath $(CURDIR)/../../../../n64),/home/claude/notareal-kit/n64)
all: nr_richmond64.z64
include $(NOTAREAL_KIT)/notareal.mk
# the game is one translation unit included by the HAL: rebuild it when any of the source changes
$(BUILD_DIR)/hal_n64.o: $(wildcard ../source/*.c) $(wildcard ../source/*.h)
$(BUILD_DIR)/nr_richmond64.dfs: filesystem/nr_logo.sprite
$(BUILD_DIR)/nr_richmond64.elf: $(BUILD_DIR)/hal_n64.o $(NOTAREAL_OBJS)
nr_richmond64.z64: N64_ROM_TITLE="RICHMOND 64"
nr_richmond64.z64: N64_ROM_HEADER=$(NOTAREAL_KIT)/ipl3_notareal.z64
nr_richmond64.z64: $(BUILD_DIR)/nr_richmond64.dfs
clean:
	rm -rf $(BUILD_DIR) filesystem/nr_logo.sprite nr_richmond64.z64
