# DUSK FOX - Game Boy endless runner
GBDK      ?= third_party/gbdk
LCC       := $(GBDK)/bin/lcc
PNG2ASSET := $(GBDK)/bin/png2asset
PYTHON    ?= python3

ROM   := build/duskfox.gb
GEN   := build/gen
OBJ   := build/obj

SPR_OPTS := -px 0 -py 0 -spr8x16 -noflip -keep_palette_order -no_palettes
MAP_OPTS := -map -noflip -keep_palette_order -no_palettes

GEN_C   := $(GEN)/fox.c $(GEN)/obst.c $(GEN)/bat.c $(GEN)/bg_play.c $(GEN)/font.c $(GEN)/logo.c
SRC_C   := $(wildcard src/*.c)
OBJS    := $(patsubst src/%.c,$(OBJ)/%.o,$(SRC_C)) $(patsubst $(GEN)/%.c,$(OBJ)/%.o,$(GEN_C))

CFLAGS  := -Isrc -I$(GEN) -Wa-l
# MBC1 + RAM + BATTERY, one 8 KB RAM bank, title in header, .sym for the debugger
LDFLAGS := -Wl-m -Wl-j -Wm-yS -Wm-yt0x03 -Wm-ya1 -Wm-yn"DUSKFOX"

all: $(ROM)

# ---- art -------------------------------------------------------------------
ART_STAMP := $(GEN)/.art
$(ART_STAMP): tools/make_art.py Makefile
	@mkdir -p res $(GEN)
	$(PYTHON) -I tools/make_art.py res $(GEN)
	$(PNG2ASSET) res/fox.png  -o $(GEN)/fox.c  -sw 32 -sh 32 $(SPR_OPTS)
	$(PNG2ASSET) res/obst.png -o $(GEN)/obst.c -sw 16 -sh 32 $(SPR_OPTS)
	$(PNG2ASSET) res/bat.png  -o $(GEN)/bat.c  -sw 16 -sh 16 $(SPR_OPTS)
	$(PNG2ASSET) res/bg_play.png -o $(GEN)/bg_play.c $(MAP_OPTS)
	$(PNG2ASSET) res/font.png -o $(GEN)/font.c $(MAP_OPTS) -keep_duplicate_tiles -tile_origin 128
	$(PNG2ASSET) res/logo.png -o $(GEN)/logo.c $(MAP_OPTS) -tile_origin 176
	@touch $@

$(GEN_C) $(GEN)/art_meta.h: $(ART_STAMP)

# ---- code ------------------------------------------------------------------
$(OBJ)/%.o: src/%.c src/*.h $(ART_STAMP)
	@mkdir -p $(OBJ)
	$(LCC) $(CFLAGS) -c -o $@ $<

$(OBJ)/%.o: $(GEN)/%.c $(ART_STAMP)
	@mkdir -p $(OBJ)
	$(LCC) $(CFLAGS) -c -o $@ $<

$(ROM): $(OBJS)
	$(LCC) $(LDFLAGS) -o $@ $(OBJS)
	@$(GBDK)/bin/romusage $(@:.gb=.map) -g || true

run: $(ROM)
	third_party/Gearboy/platforms/linux/gearboy $(ROM) $(ROM:.gb=.sym)

clean:
	rm -rf build

.PHONY: all run clean
