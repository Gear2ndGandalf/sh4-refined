"""v3.63 WP363: the Stretch Panes mock-up sheet (Room 302's window look-out), drawn from the batches winpanes_sim.h
makes (tools/out/wp363_dump.exe prints them; build it with tools/build_wp363_dump.cmd).

Each panel is a screen at its shape: the street (schematic, drawn full width as Hor+ does and moving with the pan as the
frame does), then the frame's own batches drawn as the flush draws them: the glass triangles (tw_cars.bin:4:1) and the
four post fans (tw_cars.bin:4:2), u / v linear across each triangle, the texture's colour and alpha (alpha blending),
the canvas mapped as Menus43's interface set maps it (x: 256 -+ 256 S across the width, y: 0 .. 448 down the height).
The two textures are decoded at run time from the game's data\\tw_cars.bin (read only) with SH4HDTextures' texpack.py
decoder; nothing of the game is stored.

Usage: py -3.10 -I tools/wp363_mockup.py OUT.png [GAME_DATA_DIR]
"""
import json
import os
import struct
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
DUMP = os.path.join(HERE, 'out', 'wp363_dump.exe')
TEXPACK = os.environ.get('SH4_TEXPACK_TOOLS', 'texpack_tools')  # the HD texture pack's tools folder (not in this repository)
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, 'wp363_window_stretch.png')
DATA = sys.argv[2] if len(sys.argv) > 2 else os.environ.get('SH4_DATA', 'data')  # your Silent Hill 4 folder's data\
PH = 270  # panel height (px)


def textures():
    sys.path.insert(0, TEXPACK)
    import texpack as tp
    d = open(os.path.join(DATA, 'tw_cars.bin'), 'rb').read()
    a, b = tp.entries(d)[4]
    tex = tp.bank_textures(d, a, b)
    out = {}
    for (i, w, h, fmt, lv, sizes, offs) in tex:
        l0 = d[offs[0]:offs[0] + sizes[0]]
        out[i] = (tp.key_of(l0), tp.decode(l0, w, h, fmt).astype(np.float32) / 255.0)
    assert out[1][0] == '77401db8a348ce0c' and out[2][0] == '297390163c2652bc', 'not the stock frame textures'
    return out[1][1], out[2][1]


def dump(w, h, yaw, pitch=0.0):
    r = subprocess.run([DUMP, str(w), str(h), '%.4f' % yaw, '%.4f' % pitch], capture_output=True, text=True)
    return json.loads(r.stdout)


def street(pw, ph, S, yaw):
    """a schematic courtyard in canvas units (moves with the frame: x + 256 yaw), full width (Hor+)"""
    kx, ky = pw / (512.0 * S), ph / 448.0
    X = (np.arange(pw) + 0.5 - pw / 2) / kx + 256.0 + 256.0 * yaw
    Y = (np.arange(ph) + 0.5) / ky
    xx, yy = np.meshgrid(X, Y)
    img = np.zeros((ph, pw, 3), np.float32)
    rng = np.random.default_rng(7)
    noise = rng.random((ph, pw)).astype(np.float32) * 0.04
    img[:] = np.array([0.36, 0.30, 0.26])  # brick
    brick = ((np.floor(yy / 6) % 2) * 0.03 + ((np.floor((xx + (np.floor(yy / 6) % 2) * 6) / 12) % 2) * 0.02))[..., None]
    img += brick
    win = ((xx % 110) > 30) & ((xx % 110) < 80) & ((yy % 120) > 30) & ((yy % 120) < 95) & (yy < 360)
    img[win] = np.array([0.16, 0.17, 0.19])
    sill = ((xx % 110) > 26) & ((xx % 110) < 84) & ((yy % 120) >= 95) & ((yy % 120) < 100) & (yy < 360)
    img[sill] = np.array([0.55, 0.52, 0.48])
    sky = yy < 20 + 12 * np.sin(xx / 90.0)
    img[sky] = np.array([0.42, 0.45, 0.47])
    ground = yy > 360
    img[ground] = np.array([0.30, 0.30, 0.29])
    img += noise[..., None]
    return np.clip(img, 0, 1)


def raster(img, tri, tex, kx, ky, pw, uscale=1.0, vscale=1.0):
    """one triangle: [(x, y, u, v)] canvas units -> alpha blend over img (u, v linear; bilinear, clamped)"""
    P = [(pw / 2 + (x - 256.0) * kx, y * ky, u / uscale, v / vscale) for (x, y, u, v) in tri]
    xs, ys = [p[0] for p in P], [p[1] for p in P]
    x0, x1 = max(int(np.floor(min(xs))), 0), min(int(np.ceil(max(xs))), img.shape[1])
    y0, y1 = max(int(np.floor(min(ys))), 0), min(int(np.ceil(max(ys))), img.shape[0])
    if x0 >= x1 or y0 >= y1:
        return
    gx, gy = np.meshgrid(np.arange(x0, x1) + 0.5, np.arange(y0, y1) + 0.5)
    (ax, ay, au, av), (bx, by, bu, bv), (cx, cy, cu, cv) = P
    den = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy)
    if abs(den) < 1e-9:
        return
    l1 = ((by - cy) * (gx - cx) + (cx - bx) * (gy - cy)) / den
    l2 = ((cy - ay) * (gx - cx) + (ax - cx) * (gy - cy)) / den
    l3 = 1 - l1 - l2
    m = (l1 >= -1e-6) & (l2 >= -1e-6) & (l3 >= -1e-6)
    if not m.any():
        return
    u = l1 * au + l2 * bu + l3 * cu
    v = l1 * av + l2 * bv + l3 * cv
    th, tw = tex.shape[:2]
    fx, fy = np.clip(u * tw - 0.5, 0, tw - 1), np.clip(v * th - 0.5, 0, th - 1)
    ix, iy = np.floor(fx).astype(int), np.floor(fy).astype(int)
    jx, jy = np.minimum(ix + 1, tw - 1), np.minimum(iy + 1, th - 1)
    wx, wy = (fx - ix)[..., None], (fy - iy)[..., None]
    s = (tex[iy, ix] * (1 - wx) * (1 - wy) + tex[iy, jx] * wx * (1 - wy) + tex[jy, ix] * (1 - wx) * wy + tex[jy, jx] * wx * wy)
    a = s[..., 3:4] * m[..., None]
    sub = img[y0:y1, x0:x1]
    img[y0:y1, x0:x1] = sub * (1 - a) + s[..., :3] * a


def panel(w, h, yaw, glass, posts):
    d = dump(w, h, yaw)
    S = d['S']
    pw = int(round(PH * w / h))
    kx, ky = pw / (512.0 * S), PH / 448.0
    img = street(pw, PH, S, yaw)
    g = d['glass']
    for t in range(0, len(g), 3):
        raster(img, g[t:t + 3], glass, kx, ky, pw)
    for q in d['posts']:  # a fan: (0 1 2) (0 2 3); u over 256 texels, v over 128
        raster(img, [q[0], q[1], q[2]], posts, kx, ky, pw, 256.0, 128.0)
        raster(img, [q[0], q[2], q[3]], posts, kx, ky, pw, 256.0, 128.0)
    left = min(v[0] for v in g)
    right = max(v[0] for v in g)
    sl, sr = 256.0 - 256.0 * max(S, 1.0), 256.0 + 256.0 * max(S, 1.0)
    pim = Image.fromarray((img * 255).astype(np.uint8))
    kw = w / (512.0 * S)  # px per canvas unit at the real size (the notes give real screen px)
    return pim, d, (sl - left) * kw, (right - sr) * kw, right - left


def main():
    glass, posts = textures()
    rows = [('4:3 (1440x1080): the stock frame, unchanged (Stretch is not armed at 4:3)', 1440, 1080),
            ('16:9 (1920x1080): Stretch Panes', 1920, 1080),
            ('21:9 (2560x1080): Stretch Panes', 2560, 1080),
            ('32:9 (3840x1080): Stretch Panes', 3840, 1080)]
    yaws = (-1.0, 0.0, 1.0)
    gap, top = 14, 34
    panels = []
    for (title, w, h) in rows:
        panels.append((title, [panel(w, h, y, glass, posts) for y in yaws]))
    W = max(sum(p[0].width for p in ps) + gap * (len(ps) + 1) for (_, ps) in panels)
    H = sum(PH + top + gap for _ in panels) + 40
    sheet = Image.new('RGB', (W, H), (24, 24, 28))
    dr = ImageDraw.Draw(sheet)
    dr.text((gap, 8), 'v3.63 WP363 Stretch Panes: Room 302 window look-out, yaw -1 | 0 | +1 (the stock pan ends), pitch 0; '
            'real frame textures (tw_cars.bin:4:1 glass, 4:2 posts), schematic street; from src/winpanes_sim.h via '
            'tools/wp363_dump.exe; px at each row\'s real size', fill=(230, 230, 230))
    y = 30
    for (title, ps) in panels:
        dr.text((gap, y + 6), title, fill=(220, 220, 160))
        x = gap
        for (yaw, (pim, d, bl, br, width)) in zip(yaws, ps):
            sheet.paste(pim, (x, y + top - 8))
            note = 'yaw %+.0f: %.0f units' % (yaw, width)
            if d['armed'] and yaw < 0:
                note += ', left post %.1f px past the edge' % bl
            if d['armed'] and yaw > 0:
                note += ', right post %.1f px past the edge' % br
            dr.text((x + 4, y + top - 6), note, fill=(255, 255, 255))
            x += pim.width + gap
        y += PH + top + gap
    sheet.save(OUT)
    print(OUT, sheet.size)


if __name__ == '__main__':
    main()
