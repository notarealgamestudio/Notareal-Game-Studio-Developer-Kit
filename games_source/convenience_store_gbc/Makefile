# Built with love and passion on retroable.dev

GBDK_HOME ?= /opt/gbdk/
LCC := $(GBDK_HOME)bin/lcc
TITLE ?= FORGE
CART ?= 0x00
TRACK ?= 0
EXTRA ?=
OUT := build/game.gb
SOURCES := $(wildcard src/*.c) $(wildcard src/*/*.c) $(wildcard src/*.s) $(wildcard src/*.asm)

CFLAGS := -msm83:gb -Isrc -Wf--opt-code-size
LDFLAGS := -msm83:gb -Wl-m -Wl-j -Wm-yn"$(TITLE)" -Wm-yt$(CART) -Wm-yc

.PHONY: release test jukebox assets

assets:
	mkdir -p build
	python3 tools/make_assets.py

release: assets
	$(LCC) $(CFLAGS) $(EXTRA) $(LDFLAGS) -o $(OUT) $(SOURCES)

test: assets
	$(LCC) $(CFLAGS) -DTEST_PROBE $(EXTRA) $(LDFLAGS) -o $(OUT) $(SOURCES)

jukebox: assets
	$(LCC) $(CFLAGS) -DJUKEBOX_TRACK=$(TRACK) $(LDFLAGS) -o $(OUT) $(SOURCES)
