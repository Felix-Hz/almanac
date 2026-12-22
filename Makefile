LVGL_DIR ?= /opt/lvgl
BUILD ?= build/host

CC ?= cc
AR ?= ar
OPT ?= -O2 -g
WARN := -Wall -Wextra -Werror -Wshadow -Wformat=2 -Wstrict-prototypes -Wmissing-prototypes \
        -Wvla -Wconversion -Wno-sign-conversion
CPPFLAGS := -Isrc -Itools -isystem $(LVGL_DIR) -DLV_CONF_INCLUDE_SIMPLE -D_DEFAULT_SOURCE
CFLAGS := -std=c11 $(OPT) $(WARN)
LVGL_CFLAGS := -std=gnu11 $(OPT) -w

LVGL_SRC := $(shell find $(LVGL_DIR)/src -name '*.c')
LVGL_OBJ := $(patsubst $(LVGL_DIR)/%.c,$(BUILD)/lvgl/%.o,$(LVGL_SRC))

UI_SRC := src/version.c src/theme.c src/icon.c src/widgets.c src/modal.c src/launcher.c src/shell.c src/pages.c $(wildcard src/pages/*.c)
DATA_SRC := $(wildcard src/data/*.c) src/platform/touch_map.c
FONT_SRC := $(wildcard src/fonts/*.c)
UI_OBJ := $(patsubst %.c,$(BUILD)/%.o,$(UI_SRC) $(DATA_SRC))
FONT_OBJ := $(patsubst %.c,$(BUILD)/%.o,$(FONT_SRC))

TESTS := $(patsubst tests/%.c,$(BUILD)/tests/%,$(wildcard tests/test_*.c))
SAN := -fsanitize=address,undefined -fno-omit-frame-pointer

.PHONY: all test snapshots fonts pi web clean
all: snapshots

$(BUILD)/lvgl/%.o: $(LVGL_DIR)/%.c src/lv_conf.h
	@mkdir -p $(@D)
	@$(CC) $(CPPFLAGS) $(LVGL_CFLAGS) -c $< -o $@

$(BUILD)/src/fonts/%.o: src/fonts/%.c
	@mkdir -p $(@D)
	@$(CC) $(CPPFLAGS) $(LVGL_CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -c $< -o $@

$(BUILD)/liblvgl.a: $(LVGL_OBJ)
	@rm -f $@
	@$(AR) rcs $@ $^

$(BUILD)/snapshot: $(UI_OBJ) $(FONT_OBJ) $(BUILD)/src/source_example.o $(BUILD)/tools/snapshot.o \
                   $(BUILD)/tools/png.o $(BUILD)/liblvgl.a
	$(CC) $(OPT) -o $@ $^ -lm

$(BUILD)/almanac: $(UI_OBJ) $(FONT_OBJ) $(BUILD)/src/source_live.o $(BUILD)/src/main.o \
                  $(BUILD)/src/platform/touch.o $(BUILD)/liblvgl.a
	$(CC) $(OPT) $(LDFLAGS) -static -o $@ $^ -lm

VERSION ?= $(shell git describe --tags --always --dirty 2>/dev/null || echo dev)
$(BUILD)/src/version.o: CPPFLAGS += -DALMANAC_VERSION='"$(VERSION)"'

PI_CC := zig cc -target aarch64-linux-musl
pi:
	ZIG_GLOBAL_CACHE_DIR=$(CURDIR)/build/zig ZIG_LOCAL_CACHE_DIR=$(CURDIR)/build/zig \
	$(MAKE) BUILD=build/pi CC="$(PI_CC)" OPT="-O2" LDFLAGS="-s" build/pi/almanac
	@ls -l build/pi/almanac

WEB_EXPORTS := _web_init,_web_frame,_web_pixels,_web_pointer
WEB_FLAGS := -sMODULARIZE=1 -sEXPORT_NAME=Almanac -sSINGLE_FILE=1 -sENVIRONMENT=web \
             -sEXPORTED_FUNCTIONS=$(WEB_EXPORTS) -sEXPORTED_RUNTIME_METHODS=HEAPU8 \
             -sINITIAL_MEMORY=16777216
$(BUILD)/almanac.js: $(UI_OBJ) $(FONT_OBJ) $(BUILD)/src/source_example.o $(BUILD)/src/web_main.o \
                     $(BUILD)/liblvgl.a
	$(CC) $(OPT) $(WEB_FLAGS) -o $@ $^

web:
	$(MAKE) BUILD=build/web CC=emcc AR=emar OPT="-O2" build/web/almanac.js
	cp web/index.html build/web/index.html
	cp assets/icon.svg build/web/icon.svg
	@ls -l build/web

snapshots: $(BUILD)/snapshot
	@mkdir -p build/snapshots
	TZ=Pacific/Auckland $(BUILD)/snapshot build/snapshots

$(BUILD)/tests/test_%: tests/test_%.c $(DATA_SRC) $(wildcard src/data/*.h src/platform/*.h) tests/check.h
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SAN) -o $@ $(filter %.c,$^) -lm

$(BUILD)/tests/ui_test: tests/ui_test.c tests/check.h $(UI_OBJ) $(FONT_OBJ) $(BUILD)/src/source_example.o \
                       $(BUILD)/liblvgl.a
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SAN) -o $@ $(filter-out %.h,$^) -lm

test: $(TESTS) $(BUILD)/tests/ui_test
	@for t in $^; do echo "$$t"; $$t || exit 1; done

fonts:
	tools/fonts.sh

clean:
	rm -rf build

-include $(UI_OBJ:.o=.d)

-include $(shell find $(BUILD) -name '*.d' 2>/dev/null)
