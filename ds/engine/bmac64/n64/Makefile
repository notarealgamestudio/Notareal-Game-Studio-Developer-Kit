BUILD_DIR=build
LIBDRAGON_PREVIEW = 2
include $(N64_INST)/include/n64.mk
N64_TOOLFLAGS += --size 2M
N64_ROM_ELFCOMPRESS := 0
N64_CFLAGS += $(BM_DEFS) -Wno-misleading-indentation -Wno-unused-variable -Wno-unused-function -Wno-error -std=gnu99 -O2
NOTAREAL_KIT ?= $(if $(wildcard $(abspath $(CURDIR)/../../../../n64)/notareal.mk),$(abspath $(CURDIR)/../../../../n64),/home/claude/notareal-kit/n64)
all: nr_bmac64.z64
include $(NOTAREAL_KIT)/notareal.mk
$(BUILD_DIR)/nr_bmac64.dfs: filesystem/nr_logo.sprite
$(BUILD_DIR)/nr_bmac64.elf: $(BUILD_DIR)/hal_n64.o $(BUILD_DIR)/nrg_data.o $(NOTAREAL_OBJS)
nr_bmac64.z64: N64_ROM_TITLE="BMAC GOES TO WAR"
# the career (medals, best scores, mission unlocks) is saved in the cartridge's 4 kbit EEPROM
nr_bmac64.z64: N64_ROM_SAVETYPE=eeprom4k
nr_bmac64.z64: N64_ROM_HEADER=$(NOTAREAL_KIT)/ipl3_notareal.z64
nr_bmac64.z64: $(BUILD_DIR)/nr_bmac64.dfs
clean:
	rm -rf $(BUILD_DIR) filesystem nr_bmac64.z64
