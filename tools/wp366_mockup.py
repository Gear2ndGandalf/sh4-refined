"""v3.66 WP366 (PP365): the Water Prison peep mock-up sheet, drawn from the numbers the game code uses: the black rects of
src/views_sim.h VwMaskRects (tools/out/wp366_dump.exe prints them; build it with tools/build_wp366_dump.cmd) and the mask
sprite as 0x4E8A90 builds it (760 x 762 canvas units, centred on the look target) under Menus43's interface set (x: 256
-+ 256 S across the width, y: 0 .. 448 down the height), alpha-blended as the game draws it. The mask texture (mz_peep.bin,
key d635be1c12ff8c21, 256 x 256 DXT3) is decoded at run time from the game's data folder (read only) with
tools/wideart_pack.py's DXT decoder (the loader's rules); nothing of the game is stored.

Rows: 4:3, 16:10, 16:9, 21:9, 32:9. Columns: v3.65 (BlackSides: black from the 4:3 box outward), v3.66 centred, v3.66
with the look moved +200 / +157 units (the stick turned right and down). The world behind is a schematic cell (bars).

Usage: py -3.10 -I tools/wp366_mockup.py OUT.png [GAME_DATA_DIR]
"""
import hashlib
import json
import os
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import wideart_pack as wp  # noqa: E402  (the bank reader and the DXT decoder)

DUMP = os.path.join(HERE, 'out', 'wp366_dump.exe')
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, 'wp366_peep.png')
DATA = sys.argv[2] if len(sys.argv) > 2 else os.path.join('G:' + os.sep, 'GOGGalaxy', 'Games', 'Silent Hill 4', 'data')
PH = 216  # panel height (px)
KEY = 'd635be1c12ff8c21'
SW, SH = (512.0 + 96.0) * 0.8928572, 448.0 + 96.0


def mask_alpha():
    d = open(os.path.join(DATA, 'mz_peep.bin'), 'rb').read()
    for a, b in wp.entries(d):
        for t in wp.bank_textures(d, a, b):
            if hashlib.md5(t[3]).hexdigest()[:16] == KEY:
                return wp.original_rgba(t)[:, :, 3].astype(np.float32) / 255.0
    sys.exit('mz_peep.bin: no texture with the key ' + KEY)


def world(w, h):
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    g = 0.35 + 0.25 * (y / h) + 0.1 * np.sin(x / w * 6.28)
    img = np.stack([g * 0.75, g * 0.85, g], -1)
    bars = ((x / h * 9.0) % 1.0) < 0.12  # cell bars, spaced by the height (Hor+: the wider shape sees more of them)
    img[bars] *= 0.35
    return img


def panel(alpha, w, h, mx, my, mode):
    S = 3.0 * w / (4.0 * h)
    img = world(w, h)
    x0 = 256.0 + mx - int(SW * 0.5) * 1.4
    y0 = 224.0 + my - int(SH * 0.5) * 1.4
    kx = w / (512.0 * max(S, 1.0))
    ky = h / 448.0
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32) + 0.5
    cx = (xx - w * 0.5) / kx + 256.0  # pixel centre -> canvas unit
    cy = yy / ky
    u = (cx - x0) / (SW * 1.4) * 256.0
    v = (cy - y0) / (SH * 1.4) * 256.0
    inside = (u >= 0) & (u < 256) & (v >= 0) & (v < 256)
    a = np.zeros((h, w), np.float32)
    a[inside] = alpha[v[inside].astype(int), u[inside].astype(int)]
    img = img * (1.0 - a)[..., None]  # the mask: black, alpha-blended
    info = json.loads(subprocess.check_output([DUMP, str(w), str(h), str(mx), str(my)]).decode())
    if mode == 'v365':
        pl, pr = info['pillars']
        if S > 1.001:
            img[:, :pl] = 0.0
            img[:, w - pr:] = 0.0
        note = 'v3.65: 4:3 black sides %d | %d px' % (pl, pr) if S > 1.001 else 'v3.65 = v3.66 (4:3)'
    else:
        for r in info['rects']:
            img[max(r[1], 0):min(r[3], h), max(r[0], 0):min(r[2], w)] = 0.0
        l, rt, t, b = info['widths']
        note = 'v3.66: black beyond the mask %d | %d (%d | %d) px' % (l, rt, t, b)
    pic = Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8))
    return pic, note


def main():
    if not os.path.exists(DUMP):
        sys.exit('build tools/out/wp366_dump.exe first (tools/build_wp366_dump.cmd)')
    alpha = mask_alpha()
    shapes = [('4:3', 4, 3), ('16:10', 16, 10), ('16:9', 16, 9), ('21:9', 64, 27), ('32:9', 32, 9)]
    cols = [('v365', 0, 0), ('v366', 0, 0), ('v366', 200, 157)]
    colw = PH * 32 // 9
    sheet = Image.new('RGB', (colw * 3 + 40, (PH + 34) * len(shapes) + 40), (24, 24, 24))
    dr = ImageDraw.Draw(sheet)
    dr.text((10, 8), 'v3.66 WP366: the Water Prison peep (mask mz_peep.bin decoded from the game data; black rects from '
            'views_sim.h VwMaskRects). Columns: v3.65 centred | v3.66 centred | v3.66 look moved +200 / +157 units',
            fill=(230, 230, 230))
    for r, (name, aw, ah) in enumerate(shapes):
        w = PH * aw // ah
        for c, (mode, mx, my) in enumerate(cols):
            pic, note = panel(alpha, w, PH, mx, my, mode)
            x = 10 + c * colw + (colw - w) // 2
            y = 30 + r * (PH + 34)
            sheet.paste(pic, (x, y))
            dr.rectangle([x - 1, y - 1, x + w, y + PH], outline=(90, 90, 90))
            dr.text((10 + c * colw, y + PH + 4), '%s %dx%d: %s' % (name, w, PH, note), fill=(220, 220, 160))
    sheet.save(OUT)
    print('wrote', OUT)


if __name__ == '__main__':
    main()
