CC ?= cc
PKG_CONFIG ?= pkg-config
FREETYPE_CFLAGS := $(shell $(PKG_CONFIG) --cflags freetype2)
FREETYPE_LIBS := $(shell $(PKG_CONFIG) --libs freetype2)
CPPFLAGS += $(FREETYPE_CFLAGS)
CFLAGS ?= -O2 -g
CFLAGS += -std=c11 -Wall -Wextra -fPIC
LDFLAGS ?=

LIB := lib/libwinfont-lcd.so
PROBE := build/lcd-probe
CRISP_REGULAR := fonts/Segoe-UI-Variable-Small-Crisp-Regular.ttf
CRISP_SEMIBOLD := fonts/Segoe-UI-Variable-Small-Crisp-Semibold.ttf
CRISP_BOLD := fonts/Segoe-UI-Variable-Small-Crisp-Bold.ttf

.PHONY: all check clean fonts crisp-fonts

all: $(LIB) $(PROBE)

$(LIB): src/winfont_lcd.c | lib
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -shared -Wl,-z,defs -o $@ $< -ldl $(FREETYPE_LIBS)

$(PROBE): src/lcd_probe.c | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $< $(FREETYPE_LIBS)

lib build:
	mkdir -p $@

fonts:
	./scripts/fetch-fonts.sh

crisp-fonts: fonts/SegoeUI-VF.ttf scripts/make-crisp-font.py scripts/generate-crisp-fonts.sh
	./scripts/generate-crisp-fonts.sh

check: all fonts crisp-fonts
	./scripts/test.sh

clean:
	rm -rf build lib
