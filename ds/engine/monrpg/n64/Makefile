BUILD_DIR=build
LIBDRAGON_PREVIEW = 2
include $(N64_INST)/include/n64.mk
N64_TOOLFLAGS += --size 4M
N64_ROM_ELFCOMPRESS := 0
N64_CFLAGS += -Wno-misleading-indentation -Wno-unused-variable -Wno-unused-function -Wno-error -std=gnu99 -O2 -DHAL_SCR_W=320 -DHAL_SCR_H=240 -DHAL_3D_BATTLE=1
# The IPL3/logo kit ships in this repository (n64/); fall back to an external kit folder when it is absent.
NOTAREAL_KIT ?= $(if $(wildcard $(abspath $(CURDIR)/../../../../n64)/notareal.mk),$(abspath $(CURDIR)/../../../../n64),/home/claude/notareal-kit/n64)
all: nr_mon_n64.z64
	@cp nr_mon_n64.z64 ../nr_mon_n64.z64
include $(NOTAREAL_KIT)/notareal.mk
src = hal_n64.c ../source/mon_data.c
$(BUILD_DIR)/nr_mon_n64.dfs: filesystem/nr_logo.sprite
$(BUILD_DIR)/nr_mon_n64.elf: $(BUILD_DIR)/hal_n64.o $(BUILD_DIR)/mon.o $(BUILD_DIR)/mon_data.o $(NOTAREAL_OBJS)
$(BUILD_DIR)/mon.o: ../source/mon.c ../source/mon.h ../source/font5.h ../source/softfb.h
	@mkdir -p $(dir $@)
	$(N64_CC) -c $(N64_CFLAGS) -o $@ $<
$(BUILD_DIR)/mon_data.o: ../source/mon_data.c
	@mkdir -p $(dir $@)
	$(N64_CC) -c $(N64_CFLAGS) -o $@ $<
nr_mon_n64.z64: $(BUILD_DIR)/nr_mon_n64.dfs
nr_mon_n64.z64: N64_ROM_TITLE="HOLLOW CHORUS"
nr_mon_n64.z64: N64_ROM_HEADER=$(NOTAREAL_KIT)/ipl3_notareal.z64
clean:
	rm -rf $(BUILD_DIR) filesystem nr_mon_n64.z64
