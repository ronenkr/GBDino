# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

"Dusk Fox": an endless runner for the original Game Boy (DMG), written in C with GBDK-2020 4.6.0. See [README.md](README.md) for controls and gameplay.

## Commands

```sh
make          # art -> png2asset -> lcc -> build/duskfox.gb (+ .sym/.map)
make run      # open the ROM in the locally built Gearboy, with the .sym loaded
make clean    # rm -rf build
```

There is no test suite or linter. Verify changes by running the ROM, or through the Gearboy MCP server (see below). All toolchain pieces (GBDK, SDL3, Gearboy) are in `third_party/` and are not system-installed. The Makefile uses `third_party/gbdk/bin/lcc` and `png2asset`.

## Architecture

**Art is code.** All pixel art is drawn procedurally in `tools/make_art.py` (needs Pillow). The `$(ART_STAMP)` rule in the Makefile runs it to write `res/*.png` and `build/gen/art_meta.h`. It then runs `png2asset` to produce `build/gen/*.c/.h`. Never edit `res/*.png` or `build/gen/*` by hand; change the script. Editing the script or the Makefile regenerates all art, and every `src/*.c` depends on the stamp.

`art_meta.h` is the bridge between art and code. It holds `FEET_Y`, `GROUND_LINE_Y`, frame indices (`FOX_*`, `OB_*`), `FONT_CHARS` and the hitbox tables. The hitbox tables are only emitted when `ART_META_FOX_BBOX` and similar macros are defined before the include. Geometry in `src/game.h` (`FOX_GROUND_Y`, `OB_GROUND_Y`) derives from it.

**Fixed VRAM/OAM layout** (`game.h`):
- Tile bases are fox at 0, then obstacles, then bat. Font starts at tile 128 and the logo at 176. These match the `-tile_origin` flags in the Makefile, so change both together.
- OAM slots 0-7 are the fox. Each obstacle slot uses 4 entries, starting at slot 8. The sprite budget is sized to stay within 10 sprites per scanline, which is the hardware limit.

**State machine** is in `main.c`: title, play, pause, over. The `state` variable is `uint8_t state` and is global on purpose, so it shows in the `.sym` file. `joy`/`joy_prev`/`PRESSED()`, `speed`, `world` and `score_num` are shared globals declared in `game.h`. Other modules (`player`, `obstacles`, `hud`, `sound`, `save`, `scroll`) are called from `main.c`.

**Units.** Speed is in 1/16 px per frame. `world` is distance in 1/16 px and wraps at 4096 px. The fox uses 8.8 fixed-point physics.

**Parallax** (`scroll.c`) uses the LYC interrupt to rewrite SCX at fixed scanlines. These are 15 (sky), 79 (trees) and 103 (ground), and the VBlank handler resets SCX to 0 for the HUD. The art must keep a uniform colour on each split line, because the writes can land late. The scanline constants must stay in step with the band layout drawn in `make_art.py` and the row constants in `game.h`. `main.c` derives the three SCX values from `world`.

**Day/night** cycle is a BGP/OBP0 palette fade every 700 points (`bgp_fade`, `obp_fade`, `pal_level`).

**Cartridge header** flags in the Makefile `LDFLAGS` are MBC1 + RAM + battery, one 8 KB bank (`-Wm-yt0x03 -Wm-ya1`). The hi-score lives in SRAM (`save.c`).

## Gearboy MCP

`.mcp.json` registers `third_party/Gearboy/platforms/linux/gearboy --mcp-stdio` for debugging the ROM (breakpoints, memory, screenshots, input). The path in it is absolute. Notes:
- `controller_button` needs `player: 1`.
- Under `debug_step_frame` with `mode: sync`, `press_and_release` does not auto-release. Use explicit `press` and `release`.
- Useful symbols: `_state` (0 title, 1 play, 2 pause, 3 game over), `_score`, `_hi_score`, `_score_num`, `_speed`, `_fy`, `_night_cnt`, `_pal_level`.
