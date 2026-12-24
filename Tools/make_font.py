#!/usr/bin/env python3
"""Genereaza Core/font_data.h: un atlas SDF cu cele doua fonturi ale jocului.
Se ruleaza doar cand schimbi fonturile:  pip install pillow numpy scipy freetype-py
"""
import os
import numpy as np, freetype
from scipy.ndimage import distance_transform_edt as edt

HERE = os.path.dirname(os.path.abspath(__file__))
CHARS = [chr(c) for c in range(32, 127)] + list("ăâîșțĂÂÎȘȚ×•–…„”’é")
SS, PAD, W = 6, 7, 1024
FONTS = [
    (["BagelFatOne.ttf"], 58),
    (["Rubik600.ttf", "Rubik600-ext.ttf"], 38),
]
# Bagel Fat One nu are ă, ș, ț: le compunem din litera de baza si semn.
COMPOSE = {"ă": ("a", "breve"), "Ă": ("A", "breve"), "ș": ("s", ","), "ț": ("t", ","), "Ș": ("S", ","), "Ț": ("T", ",")}


def raster(face, ch):
    face.load_char(ch, freetype.FT_LOAD_RENDER | freetype.FT_LOAD_NO_HINTING)
    g = face.glyph
    b = g.bitmap
    a = np.array(b.buffer, np.uint8).reshape(b.rows, b.pitch)[:, : b.width] if b.rows else np.zeros((0, 0), np.uint8)
    return a, g.bitmap_left, -g.bitmap_top, g.linearHoriAdvance / 65536


def merge(items):
    x0 = min(x for a, x, y in items); y0 = min(y for a, x, y in items)
    x1 = max(x + a.shape[1] for a, x, y in items); y1 = max(y + a.shape[0] for a, x, y in items)
    out = np.zeros((y1 - y0, x1 - x0), np.uint8)
    for a, x, y in items:
        s = out[y - y0 : y - y0 + a.shape[0], x - x0 : x - x0 + a.shape[1]]
        np.maximum(s, a, out=s)
    return out, x0, y0


def breve(w, th):
    h = int(w * 0.5)
    yy, xx = np.mgrid[0 : h + th, 0 : w]
    cx, r = w / 2, w / 2 - th / 2
    d = np.abs(np.hypot((xx - cx), (yy - th / 2) * 1.35) - r)
    m = (d < th / 2) & (yy > th / 2)
    for ex in (th / 2, w - th / 2):
        m |= np.hypot(xx - ex, yy - th / 2) < th / 2
    return (m * 255).astype(np.uint8)


def glyph(faces, ch, px):
    for f in faces:
        if f.get_char_index(ch):
            return raster(f, ch)
    if ch in COMPOSE:
        base, mark = COMPOSE[ch]
        a, x, y, adv = raster(faces[0], base)
        mid = x + a.shape[1] / 2
        if mark == "breve":
            m = breve(int(px * SS * 0.36), int(px * SS * 0.115))
            return *merge([(a, x, y), (m, int(mid - m.shape[1] / 2), int(y - m.shape[0] - px * SS * 0.045))]), adv
        m, _, _, _ = raster(faces[0], ",")
        m = m[:: 1, :: 1]
        k = 0.72
        ys = (np.arange(int(m.shape[0] * k)) / k).astype(int); xs = (np.arange(int(m.shape[1] * k)) / k).astype(int)
        m = m[ys][:, xs]
        return *merge([(a, x, y), (m, int(mid - m.shape[1] / 2), int(px * SS * 0.055))]), adv
    raise SystemExit(f"lipseste {ch!r}")


cells = []
metrics = []
for fi, (files, px) in enumerate(FONTS):
    faces = [freetype.Face(os.path.join(HERE, "fonts", f)) for f in files]
    for f in faces:
        f.set_pixel_sizes(0, px * SS)
    cap = -raster(faces[0], "H")[2] / (px * SS)
    metrics.append((px, cap))
    for ch in CHARS:
        a, x, y, adv = glyph(faces, ch, px)
        if a.size == 0:
            cells.append((fi, ch, None, 0, 0, adv / SS / px)); continue
        p = PAD * SS
        # Aliniem la grila atlasului ca decuparea sa cada pe pixeli intregi.
        gx = (x - p) // SS * SS; gy = (y - p) // SS * SS
        w = -(-(x + a.shape[1] + p - gx) // SS) * SS; h = -(-(y + a.shape[0] + p - gy) // SS) * SS
        big = np.zeros((h, w), bool)
        big[y - gy : y - gy + a.shape[0], x - gx : x - gx + a.shape[1]] = a > 127
        d = edt(big) - edt(~big)
        d = d.reshape(h // SS, SS, w // SS, SS).mean((1, 3)) / SS
        sdf = np.clip(128 + d / PAD * 127, 0, 255).astype(np.uint8)
        cells.append((fi, ch, sdf, gx / SS / px, gy / SS / px, adv / SS / px))

order = sorted((i for i, c in enumerate(cells) if c[2] is not None), key=lambda i: -cells[i][2].shape[0])
pos = {}; x = y = row = 0
for i in order:
    h, w = cells[i][2].shape
    if x + w > W:
        x = 0; y += row; row = 0
    pos[i] = (x, y); x += w; row = max(row, h)
H = -(-(y + row) // 4) * 4
atlas = np.zeros((H, W), np.uint8)
for i, (x, y) in pos.items():
    s = cells[i][2]; atlas[y : y + s.shape[0], x : x + s.shape[1]] = s

rle = []
flat = atlas.ravel(); n = len(flat); i = 0
nz = np.flatnonzero(np.diff(np.concatenate(([1], (flat != 0).astype(np.int8), [1]))) != 0)
while i < n:
    if flat[i] == 0:
        j = i
        while j < n and flat[j] == 0 and j - i < 255:
            j += 1
        rle += [0, j - i]; i = j
    else:
        rle.append(int(flat[i])); i += 1

with open(os.path.join(HERE, "..", "Core", "font_data.h"), "w") as f:
    f.write("// Generat de Tools/make_font.py - nu edita manual.\n#pragma once\n")
    f.write(f"static const int kAtlasW = {W}, kAtlasH = {H};\n")
    f.write(f"static const float kAtlasSpread = {PAD}.0f;\n")
    f.write("struct FontMetric { float px, cap; };\n")
    f.write("static const FontMetric kFonts[] = {" + ", ".join(f"{{{p}.0f, {c:.4f}f}}" for p, c in metrics) + "};\n")
    f.write("struct GlyphRow { int font; unsigned code; short x, y, w, h; float ox, oy, adv; };\n")
    f.write("static const GlyphRow kGlyphs[] = {\n")
    for i, (fi, ch, s, ox, oy, adv) in enumerate(cells):
        px, py = pos.get(i, (0, 0)); h, w = s.shape if s is not None else (0, 0)
        f.write(f"{{{fi},{ord(ch)},{px},{py},{w},{h},{ox:.4f}f,{oy:.4f}f,{adv:.4f}f}},\n")
    f.write("};\n")
    f.write(f"static const unsigned kAtlasRleLen = {len(rle)};\nstatic const unsigned char kAtlasRle[] = {{\n")
    for k in range(0, len(rle), 40):
        f.write(",".join(map(str, rle[k : k + 40])) + ",\n")
    f.write("};\n")
print("atlas", W, H, "rle", len(rle))
if os.environ.get("PREVIEW"):
    from PIL import Image
    Image.fromarray(atlas).save(os.environ["PREVIEW"])
