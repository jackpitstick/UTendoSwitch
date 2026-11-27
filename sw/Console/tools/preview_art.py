#!/usr/bin/env python3
"""Render every Demon Tower sprite in games/demontower/art.c to art_preview.png and check row lengths.

    python3 tools/preview_art.py [out.png]

Needs Pillow (pip install pillow).
"""
import os
import re
import sys

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = open(os.path.join(HERE, "..", "games", "demontower", "art.c")).read()

pal = {}
for ch, val in re.findall(r"P\('(.)'\)\s*=\s*0x([0-9A-Fa-f]{4})", SRC):
    v = int(val, 16)
    pal[ch] = (((v >> 11) & 31) * 255 // 31, ((v >> 5) & 63) * 255 // 63, (v & 31) * 255 // 31)

sprites = []
for name, body in re.findall(r"static const SpriteRows (\w+) = \{(.*?)\};", SRC, re.S):
    rows = re.findall(r'"([^"]*)"', body)
    bad = [i for i, r in enumerate(rows) if len(r) != 16]
    if len(rows) != 16 or bad:
        sys.exit(f"{name}: expected 16 rows of 16 chars, got {len(rows)} rows, bad rows {bad}")
    unknown = sorted({c for r in rows for c in r if c != "." and c not in pal})
    if unknown:
        sys.exit(f"{name}: letters not in palette: {unknown}")
    sprites.append((name, rows))

S, PAD, COLS = 8, 24, 6
w = COLS * (16 * S + PAD) + PAD
h = ((len(sprites) + COLS - 1) // COLS) * (16 * S + PAD + 14) + PAD
img = Image.new("RGB", (w, h), (40, 40, 48))
d = ImageDraw.Draw(img)
for i, (name, rows) in enumerate(sprites):
    ox = PAD + (i % COLS) * (16 * S + PAD)
    oy = PAD + (i // COLS) * (16 * S + PAD + 14)
    d.rectangle([ox - 1, oy - 1, ox + 16 * S, oy + 16 * S], outline=(90, 90, 100))
    for y, r in enumerate(rows):
        for x, c in enumerate(r):
            if c != ".":
                d.rectangle([ox + x * S, oy + y * S, ox + x * S + S - 1, oy + y * S + S - 1], fill=pal[c])
    d.text((ox, oy + 16 * S + 2), name, fill=(220, 220, 220))
out = sys.argv[1] if len(sys.argv) > 1 else "art_preview.png"
img.save(out)
print(f"{len(sprites)} sprites OK -> {out}")
