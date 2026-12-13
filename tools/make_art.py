#!/usr/bin/env python3
"""Generate all original pixel art for "Dusk Fox" as 4-shade indexed PNGs.

Colour indices (what the Game Boy sees):
  BG     : 0 = sky/white, 1 = light, 2 = dark, 3 = black
  sprites: 0 = transparent, 1 = white, 2 = fox body, 3 = outline
            (OBP0 = 0xE0 by day: 1->white, 2->dark grey, 3->black;
                    0xD0 at night: 2->light grey)

Outputs (into <outdir>, default ./res):
  fox.png   16x16 frames: runA runB jump duckA duckB hurt
  obst.png  16x32 frames: log stump rocks mushrooms   (bottom aligned)
  bat.png   16x16 frames: wings-up wings-down
  bg_play.png 256x144 parallax scene (wraps at 32 tiles)
  font.png  8x8 glyphs, order given by FONT_CHARS
  logo.png  128x16 title logo
  art_meta.h  bounding boxes for hitboxes (into <gendir>)
  preview_*.png  x4 previews with real DMG colours (not used by the build)
"""
import math
import os
import sys

from PIL import Image

OUT = sys.argv[1] if len(sys.argv) > 1 else "res"
GEN = sys.argv[2] if len(sys.argv) > 2 else "build/gen"
os.makedirs(OUT, exist_ok=True)
os.makedirs(GEN, exist_ok=True)

PNG_PAL = [(255, 255, 255), (170, 170, 170), (85, 85, 85), (0, 0, 0)]
DMG = [(224, 248, 208), (136, 192, 112), (52, 104, 86), (8, 24, 32)]


# --------------------------------------------------------------------------- helpers
def grid(w, h, v=0):
    return [[v] * w for _ in range(h)]


def put(g, x, y, c):
    if 0 <= y < len(g) and 0 <= x < len(g[0]):
        g[y][x] = c


def ellipse(g, cx, cy, rx, ry, c):
    for y in range(len(g)):
        for x in range(len(g[0])):
            if ((x + 0.5 - cx) / rx) ** 2 + ((y + 0.5 - cy) / ry) ** 2 <= 1.0:
                g[y][x] = c


def rect(g, x0, y0, x1, y1, c):
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            put(g, x, y, c)


def poly(g, pts, c):
    n = len(pts)
    for y in range(len(g)):
        for x in range(len(g[0])):
            px, py = x + 0.5, y + 0.5
            inside = False
            j = n - 1
            for i in range(n):
                xi, yi = pts[i]
                xj, yj = pts[j]
                if (yi > py) != (yj > py) and px < (xj - xi) * (py - yi) / (yj - yi) + xi:
                    inside = not inside
                j = i
            if inside:
                g[y][x] = c


def pixels(g, pts, c):
    for x, y in pts:
        put(g, x, y, c)


def outline(g, fill=(1, 2), col=3):
    h, w = len(g), len(g[0])
    src = [row[:] for row in g]
    for y in range(h):
        for x in range(w):
            if src[y][x] != 0:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = x + dx, y + dy
                if 0 <= nx < w and 0 <= ny < h and src[ny][nx] in fill:
                    g[y][x] = col
                    break


def bbox(g):
    xs = [x for row in g for x, v in enumerate(row) if v]
    ys = [y for y, row in enumerate(g) if any(row)]
    return min(xs), min(ys), max(xs) - min(xs) + 1, max(ys) - min(ys) + 1


def sheet(frames):
    h = len(frames[0])
    w = len(frames[0][0])
    out = grid(w * len(frames), h)
    for i, f in enumerate(frames):
        for y in range(h):
            for x in range(w):
                out[y][i * w + x] = f[y][x]
    return out


def save(g, name, preview_map=None, scale=4):
    h, w = len(g), len(g[0])
    img = Image.new("P", (w, h))
    flat = []
    for c in PNG_PAL:
        flat += list(c)
    img.putpalette(flat)
    img.putdata([v for row in g for v in row])
    img.save(os.path.join(OUT, name), bits=2)
    if preview_map is not None:
        pv = Image.new("RGB", (w, h))
        pv.putdata([preview_map[v] for row in g for v in row])
        pv = pv.resize((w * scale, h * scale), Image.NEAREST)
        pv.save(os.path.join(OUT, "preview_" + name))


# sprite preview: transparent shown as sky
SPR_PREVIEW = {0: (200, 220, 255), 1: DMG[0], 2: DMG[2], 3: DMG[3]}
BG_PREVIEW = {i: DMG[i] for i in range(4)}

# --------------------------------------------------------------------------- fox
W, B, K = 1, 2, 3  # white, body, black


def blocks(g, pts, c, s=2):
    """Draw 1x-grid points as s*s blocks (legs, eyes) on the 2x canvas."""
    for x, y in pts:
        rect(g, x * s, y * s, x * s + s - 1, y * s + s - 1, c)


def fox_upright(legs, hurt=False, tail_up=0.0):
    """32x32 fox, feet on row 31, facing right."""
    g = grid(32, 32)
    t = tail_up * 2
    # big bushy tail, raised behind, white tip
    ellipse(g, 7.0, 16.6 - t, 6.6, 4.4, B)
    ellipse(g, 2.8, 13.4 - t, 2.9, 2.9, W)
    # body with white belly
    ellipse(g, 15.4, 19.2, 8.8, 5.0, B)
    for y in (22, 23):
        for x in range(11, 22):
            if g[y][x] == B:
                g[y][x] = W
    # neck + head
    ellipse(g, 21.0, 15.0, 3.4, 4.0, B)
    ellipse(g, 23.8, 11.4, 5.2, 4.4, B)
    rect(g, 27, 11, 31, 13, B)                  # long snout
    rect(g, 23, 14, 31, 15, W)                  # white chin / cheek
    ellipse(g, 24.5, 15.2, 3.0, 1.8, W)
    # pointed ears with white inside
    poly(g, [(19.0, 8.5), (20.6, 1.0), (24.6, 7.5)], B)
    poly(g, [(24.4, 7.5), (27.8, 1.0), (29.0, 8.5)], B)
    # legs: two 3-point strokes on the 1x grid, drawn body-coloured then outlined
    blocks(g, [(legs[0][0], 12), (legs[3][0], 12)] + legs, B)
    outline(g)
    blocks(g, [legs[2], legs[5]], K)            # paws
    pixels(g, [(21, 4), (21, 5), (22, 6), (27, 4), (27, 5), (26, 6)], W)
    # face
    if hurt:
        for i in range(-2, 3):
            put(g, 24 + i, 10 + i, K)
            put(g, 24 + i, 10 - i, K)
        rect(g, 28, 14, 29, 14, K)              # open mouth
    else:
        rect(g, 24, 9, 25, 11, K)               # eye
        put(g, 24, 9, W)                        # glint
    rect(g, 30, 11, 31, 12, K)                  # nose
    return g


def fox_duck(legs):
    """32x32 fox crouched low and long; top of the ears around row 15."""
    g = grid(32, 32)
    ellipse(g, 5.4, 24.2, 5.4, 3.2, B)          # tail stretched back
    ellipse(g, 1.8, 23.4, 2.2, 2.2, W)          # tail tip
    ellipse(g, 15.0, 25.6, 9.4, 3.8, B)         # long low body
    for x in range(10, 22):
        if g[28][x] == B:
            g[28][x] = W
    ellipse(g, 25.0, 23.2, 4.8, 3.9, B)         # head
    rect(g, 28, 23, 31, 25, B)                  # snout
    rect(g, 25, 26, 31, 27, W)                  # chin
    poly(g, [(19.5, 21.0), (16.0, 17.0), (24.0, 20.0)], B)   # ears laid back
    poly(g, [(22.5, 20.0), (20.0, 16.0), (27.0, 20.0)], B)
    blocks(g, legs, B)
    outline(g)
    blocks(g, legs, K)
    rect(g, 26, 21, 27, 22, K)                  # eye
    rect(g, 30, 23, 31, 24, K)                  # nose
    return g


FOX_FRAMES = [
    fox_upright([(6, 13), (5, 14), (4, 15), (11, 13), (12, 14), (13, 15)]),            # runA
    fox_upright([(7, 13), (7, 14), (8, 15), (10, 13), (9, 14), (9, 15)], tail_up=0.6),  # runB
    fox_upright([(6, 13), (5, 13), (4, 14), (11, 13), (12, 13), (13, 12)], tail_up=1.0),  # jump
    fox_duck([(4, 15), (10, 15)]),                                                     # duckA
    fox_duck([(5, 15), (9, 15)]),                                                      # duckB
    fox_upright([(7, 13), (7, 14), (7, 15), (10, 13), (10, 14), (10, 15)], hurt=True),  # hurt
]
FOX_NAMES = ["RUN_A", "RUN_B", "JUMP", "DUCK_A", "DUCK_B", "HURT"]

# --------------------------------------------------------------------------- obstacles (16x32, bottom aligned)


def obst_log():
    g = grid(16, 32)
    rect(g, 3, 23, 14, 30, B)
    ellipse(g, 3.0, 27.0, 2.6, 4.0, W)
    outline(g)
    pixels(g, [(3, 27), (2, 26), (3, 26)], B)        # growth ring
    pixels(g, [(6, 25), (7, 25), (8, 25), (10, 28), (11, 28), (12, 28), (8, 29)], K)
    pixels(g, [(12, 22), (13, 21), (13, 20)], K)      # twig
    return g


def obst_stump():
    g = grid(16, 32)
    rect(g, 4, 13, 11, 30, B)
    rect(g, 2, 27, 13, 30, B)                         # root flare
    ellipse(g, 7.5, 13.0, 4.0, 1.6, W)                # cut top
    outline(g)
    pixels(g, [(6, 13), (7, 13), (8, 13)], B)         # rings
    for y in range(16, 29, 3):
        pixels(g, [(6, y), (6, y + 1)], K)
        pixels(g, [(9, y + 1), (9, y + 2)], K)
    pixels(g, [(12, 18), (13, 17), (14, 17)], K)      # snapped branch
    return g


def obst_rocks():
    g = grid(16, 32)
    ellipse(g, 6.0, 27.0, 5.4, 4.6, B)
    ellipse(g, 11.8, 28.4, 3.6, 3.2, W)
    outline(g)
    pixels(g, [(4, 24), (5, 24), (3, 25)], W)         # highlight
    pixels(g, [(7, 27), (8, 28), (9, 28)], K)         # crack
    return g


def obst_mushrooms():
    g = grid(16, 32)
    rect(g, 4, 23, 6, 30, W)                          # big stem
    ellipse(g, 5.5, 22.0, 5.0, 3.6, B)
    for y in range(22, 26):
        for x in range(16):
            if g[y][x] == B and y >= 22:
                g[y][x] = 0 if y > 22 else B
    rect(g, 4, 23, 6, 30, W)
    rect(g, 11, 26, 12, 30, W)                        # small stem
    ellipse(g, 11.9, 26.0, 3.2, 2.6, B)
    for x in range(16):
        if g[27][x] == B:
            g[27][x] = 0
    rect(g, 11, 26, 12, 30, W)
    outline(g)
    pixels(g, [(3, 19), (7, 20), (5, 21), (12, 24)], W)  # spots
    return g


OBST_FRAMES = [obst_log(), obst_stump(), obst_rocks(), obst_mushrooms()]
OBST_NAMES = ["LOG", "STUMP", "ROCKS", "MUSH"]

# --------------------------------------------------------------------------- bat (16x16)


def bat(up):
    g = grid(16, 16)
    if up:
        poly(g, [(6.5, 7), (1, 1.5), (2.5, 5.5), (0.5, 7.5), (6.5, 9)], B)
        poly(g, [(9.5, 7), (15, 1.5), (13.5, 5.5), (15.5, 7.5), (9.5, 9)], B)
    else:
        poly(g, [(6.5, 7), (0.5, 8), (2, 10), (1.5, 13), (6.5, 10)], B)
        poly(g, [(9.5, 7), (15.5, 8), (14, 10), (14.5, 13), (9.5, 10)], B)
    outline(g)
    ellipse(g, 8.0, 8.5, 2.3, 3.0, K)
    pixels(g, [(6, 5), (9, 5), (6, 4), (9, 4)], K)    # ears
    pixels(g, [(7, 7), (9, 7)], W)                    # eyes
    return g


BAT_FRAMES = [bat(True), bat(False)]

# --------------------------------------------------------------------------- font
FONT_CHARS = " 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ!-.:"
GLYPHS = {
    "0": "01110 10001 10011 10101 11001 10001 01110", "1": "00100 01100 00100 00100 00100 00100 01110",
    "2": "01110 10001 00001 00010 00100 01000 11111", "3": "11111 00010 00100 00010 00001 10001 01110",
    "4": "00010 00110 01010 10010 11111 00010 00010", "5": "11111 10000 11110 00001 00001 10001 01110",
    "6": "00110 01000 10000 11110 10001 10001 01110", "7": "11111 00001 00010 00100 01000 01000 01000",
    "8": "01110 10001 10001 01110 10001 10001 01110", "9": "01110 10001 10001 01111 00001 00010 01100",
    "A": "01110 10001 10001 11111 10001 10001 10001", "B": "11110 10001 10001 11110 10001 10001 11110",
    "C": "01110 10001 10000 10000 10000 10001 01110", "D": "11100 10010 10001 10001 10001 10010 11100",
    "E": "11111 10000 10000 11110 10000 10000 11111", "F": "11111 10000 10000 11110 10000 10000 10000",
    "G": "01110 10001 10000 10111 10001 10001 01111", "H": "10001 10001 10001 11111 10001 10001 10001",
    "I": "01110 00100 00100 00100 00100 00100 01110", "J": "00111 00010 00010 00010 00010 10010 01100",
    "K": "10001 10010 10100 11000 10100 10010 10001", "L": "10000 10000 10000 10000 10000 10000 11111",
    "M": "10001 11011 10101 10101 10001 10001 10001", "N": "10001 10001 11001 10101 10011 10001 10001",
    "O": "01110 10001 10001 10001 10001 10001 01110", "P": "11110 10001 10001 11110 10000 10000 10000",
    "Q": "01110 10001 10001 10001 10101 10010 01101", "R": "11110 10001 10001 11110 10100 10010 10001",
    "S": "01111 10000 10000 01110 00001 00001 11110", "T": "11111 00100 00100 00100 00100 00100 00100",
    "U": "10001 10001 10001 10001 10001 10001 01110", "V": "10001 10001 10001 10001 10001 01010 00100",
    "W": "10001 10001 10001 10101 10101 10101 01010", "X": "10001 10001 01010 00100 01010 10001 10001",
    "Y": "10001 10001 10001 01010 00100 00100 00100", "Z": "11111 00001 00010 00100 01000 10000 11111",
    "!": "00100 00100 00100 00100 00100 00000 00100", "-": "00000 00000 00000 11111 00000 00000 00000",
    ".": "00000 00000 00000 00000 00000 01100 01100", ":": "00000 01100 01100 00000 01100 01100 00000",
    " ": "00000 00000 00000 00000 00000 00000 00000",
}


def glyph_rows(ch):
    return GLYPHS[ch].split()


font = grid(8 * len(FONT_CHARS), 8)
for i, ch in enumerate(FONT_CHARS):
    for y, row in enumerate(glyph_rows(ch)):
        for x, bit in enumerate(row):
            if bit == "1":
                font[y][i * 8 + 1 + x] = 3

# --------------------------------------------------------------------------- logo 128x16
LOGO_TEXT = "DUSK FOX"
logo = grid(128, 16)
for layer, (off, col) in enumerate(((1, 2), (0, 3))):
    for i, ch in enumerate(LOGO_TEXT):
        for y, row in enumerate(glyph_rows(ch)):
            for x, bit in enumerate(row):
                if bit == "1":
                    rect(logo, i * 16 + 2 + x * 2 + off, 1 + y * 2 + off,
                         i * 16 + 3 + x * 2 + off, 2 + y * 2 + off, col)

# --------------------------------------------------------------------------- play background 256x144
bg = grid(256, 144)

# stars: tile-aligned variants so they cost few tiles
STAR_PATTERNS = [
    [(3, 3, 2)],
    [(4, 3, 1), (3, 4, 1), (5, 4, 1), (4, 5, 1), (4, 4, 2)],
    [(2, 2, 2), (6, 5, 1)],
]
STARS = [(1, 3, 0), (5, 6, 1), (9, 2, 2), (13, 5, 0), (17, 3, 1), (20, 7, 2),
         (27, 6, 0), (30, 2, 1), (11, 8, 0), (25, 2, 2), (3, 7, 2), (15, 7, 1)]
for tx, ty, p in STARS:
    for x, y, c in STAR_PATTERNS[p]:
        bg[ty * 8 + y][tx * 8 + x] = c

# crescent moon, tiles (22..23, 3..4)
mx, my = 22 * 8, 3 * 8
for y in range(16):
    for x in range(16):
        inside = (x + 0.5 - 8) ** 2 + (y + 0.5 - 8) ** 2 <= 6.6 ** 2
        bite = (x + 0.5 - 11) ** 2 + (y + 0.5 - 5.8) ** 2 <= 5.4 ** 2
        if inside and not bite:
            bg[my + y][mx + x] = 2
for x, y in ((4, 9), (6, 12), (3, 6)):
    bg[my + y][mx + x] = 1


def wrap_put(x, y, c):
    bg[y][x % 256] = c


# tree line, rows 10..12 (y 80..103), period 128 px
TREES = [(6, 22), (19, 15), (31, 23), (46, 17), (59, 21), (73, 14), (87, 23), (101, 16), (115, 20)]
for base in (0, 128):
    for cx, hgt in TREES:
        top = 103 - hgt
        for y in range(top, 104):
            r = y - top
            half = 0.6 + (r % 6) * 0.55 + r * 0.22
            for x in range(int(math.floor(cx - half)), int(math.ceil(cx + half)) + 1):
                if abs(x + 0.5 - (cx + 0.5)) <= half:
                    wrap_put(base + x, y, 1)
# undergrowth band with bumpy top; last 2 lines solid (hides LYC split)
for x in range(256):
    top = 97 + int(round(1.6 + 1.6 * math.sin(x * 2 * math.pi / 32) + 0.8 * math.sin(x * 2 * math.pi / 64)))
    for y in range(top, 104):
        bg[y][x] = 1

# ground, rows 13..17 (y 104..143), period 64 px for the edge
GROUND_LINE = 108
for x in range(256):
    bg[GROUND_LINE][x] = 3
for base in range(0, 256, 64):
    for x in (10, 11, 12, 13, 40, 41, 42):                # small bumps
        bg[GROUND_LINE - 1][base + x] = 3
    for x0 in (24, 52):                                   # grass tufts
        pixels(bg, [(base + x0, 106), (base + x0 + 1, 107), (base + x0 + 2, 105), (base + x0 + 3, 107), (base + x0 + 4, 106)], 2)
    for x0, y0, ln, c in ((3, 111, 3, 2), (19, 112, 2, 3), (33, 110, 4, 2), (47, 113, 2, 2), (58, 111, 1, 3)):
        for i in range(ln):
            bg[y0][base + x0 + i] = c
for base in range(0, 256, 128):                           # sparse deeper pebbles
    for x0, y0, ln, c in ((9, 119, 2, 2), (44, 124, 3, 2), (70, 117, 1, 3), (97, 129, 2, 2), (120, 136, 3, 1), (30, 133, 2, 1)):
        for i in range(ln):
            bg[y0][base + x0 + i] = c


def count_tiles(g):
    seen = set()
    for ty in range(len(g) // 8):
        for tx in range(len(g[0]) // 8):
            seen.add(tuple(tuple(g[ty * 8 + y][tx * 8:tx * 8 + 8]) for y in range(8)))
    return len(seen)


n_bg = count_tiles(bg)
n_logo = count_tiles(logo)
assert n_bg <= 128, f"bg uses {n_bg} tiles"
assert len(FONT_CHARS) <= 48
assert n_logo <= 64, f"logo uses {n_logo} tiles"

# --------------------------------------------------------------------------- write PNGs
save(sheet(FOX_FRAMES), "fox.png", SPR_PREVIEW, 4)
save(sheet(OBST_FRAMES), "obst.png", SPR_PREVIEW, 6)
save(sheet(BAT_FRAMES), "bat.png", SPR_PREVIEW, 6)
save(font, "font.png", BG_PREVIEW, 4)
save(logo, "logo.png", BG_PREVIEW, 4)
save(bg, "bg_play.png", BG_PREVIEW, 3)

# mock-up of a gameplay screen (first 160 px) for eyeballing
SPR_TO_SHADE = {1: 0, 2: 2, 3: 3}
mock = [row[:160] for row in bg]


def blit(frame, x0, y0):
    for y, row in enumerate(frame):
        for x, v in enumerate(row):
            if v and 0 <= x0 + x < 160 and 0 <= y0 + y < 144:
                mock[y0 + y][x0 + x] = SPR_TO_SHADE[v]


FEET_Y = 109
blit(FOX_FRAMES[0], 8, FEET_Y - 31)
blit(OBST_FRAMES[0], 60, FEET_Y - 31)
blit(OBST_FRAMES[1], 90, FEET_Y - 31)
blit(OBST_FRAMES[2], 118, FEET_Y - 31)
blit(OBST_FRAMES[3], 140, FEET_Y - 31)
blit(BAT_FRAMES[0], 70, 60)
blit(FOX_FRAMES[3], 34, FEET_Y - 31)
for i, ch in enumerate("HI 00420  00137"):
    idx = FONT_CHARS.index(ch)
    for y in range(8):
        for x in range(8):
            if font[y][idx * 8 + x]:
                mock[y][40 + i * 8 + x] = 3
pv = Image.new("RGB", (160, 144))
pv.putdata([DMG[v] for row in mock for v in row])
pv.resize((480, 432), Image.NEAREST).save(os.path.join(OUT, "preview_mock.png"))

# --------------------------------------------------------------------------- metadata header
with open(os.path.join(GEN, "art_meta.h"), "w") as f:
    f.write("/* generated by tools/make_art.py - do not edit */\n#ifndef ART_META_H\n#define ART_META_H\n\n")
    f.write(f'#define FONT_CHARS "{FONT_CHARS}"\n#define GROUND_LINE_Y {GROUND_LINE}\n#define FEET_Y {FEET_Y}\n\n')
    for i, n in enumerate(FOX_NAMES):
        f.write(f"#define FOX_{n} {i}\n")
    for i, n in enumerate(OBST_NAMES):
        f.write(f"#define OB_{n} {i}\n")
    f.write(f"#define OB_BAT {len(OBST_NAMES)}\n#define OB_TYPES {len(OBST_NAMES) + 1}\n\n")
    f.write("/* bounding boxes {x, y, w, h} of opaque pixels inside each frame */\n")
    f.write("#ifdef ART_META_FOX_BBOX\nstatic const uint8_t fox_bbox[][4] = {\n")
    for fr in FOX_FRAMES:
        f.write("    {%d, %d, %d, %d},\n" % bbox(fr))
    f.write("};\n#endif\n#ifdef ART_META_OBST_BBOX\nstatic const uint8_t obst_bbox[][4] = {\n")
    for fr in OBST_FRAMES + [BAT_FRAMES[0]]:
        f.write("    {%d, %d, %d, %d},\n" % bbox(fr))
    f.write("};\n#endif\n\n#endif\n")

print(f"art ok: bg tiles={n_bg} logo tiles={n_logo} font glyphs={len(FONT_CHARS)}")
