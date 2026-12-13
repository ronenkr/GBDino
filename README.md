# Dusk Fox

An original endless runner for the original Game Boy (DMG). A fox runs through a forest at dusk: jump logs, stumps, rocks and mushrooms, and duck under bats. The speed keeps rising and dusk turns to night every 700 points. The hi-score is saved to battery SRAM.

## Controls
| Button      | Action                                  |
|-------------|-----------------------------------------|
| A / Up      | Jump (hold for a higher jump)           |
| Down / B    | Duck; in the air, fall faster           |
| Start       | Start game / pause                      |
| A (game over) | Restart                              |

## Build and run
```sh
make          # tools/make_art.py -> res/*.png -> png2asset -> lcc -> build/duskfox.gb (+ .sym)
make run      # opens the ROM in the locally built Gearboy
```
All tools live in `third_party/`:
- GBDK-2020 4.6.0
- SDL3, built from source
- Gearboy 3.8.23, built from source against that SDL3

## Layout
- `tools/make_art.py`: all pixel art, drawn in code. Writes the PNGs in `res/` (plus `preview_*.png`) and `build/gen/art_meta.h` (hitboxes).
- `src/main.c`: state machine (title / play / pause / game over), score, speed ramp, day/night fade.
- `src/player.c`: fox physics (8.8 fixed point), variable-height jump, input buffer, duck.
- `src/obstacles.c`: obstacle pool, spawning (the gap scales with speed), collision.
- `src/scroll.c`: parallax. An LYC interrupt sets SCX separately for the sky, tree and ground bands.
- `src/hud.c`: font text and BCD score.
- `src/sound.c`: sound effects on the raw APU registers.
- `src/save.c`: SRAM hi-score.

## Gearboy MCP
`.mcp.json` registers Gearboy's MCP server for Claude Code, using the stdio transport. Run `/mcp` or restart Claude Code to connect.

Notes for scripted tests:
- `controller_button` needs `player: 1`.
- Under `debug_step_frame` with `mode: sync`, `press_and_release` does not auto-release. Use explicit `press` and `release` instead.
- Useful symbols: `_state` (0 title, 1 play, 2 pause, 3 game over), `_score`, `_hi_score`, `_score_num`, `_speed`, `_fy`, `_night_cnt`, `_pal_level`.
