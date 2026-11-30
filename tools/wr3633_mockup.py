"""v3.63.3 WP3633: the street's reach mock-up sheet (Room 302's window look-out), drawn from the numbers the code uses:
the street camera from src/winreach_sim.h (tools/out/wr3633_dump.exe; build it with tools/build_wr3633_dump.cmd) and the
frame's batches from src/winpanes_sim.h (tools/out/wp363_dump.exe, tools/build_wp363_dump.cmd; drawn with
tools/wp363_mockup.py's textures and rasteriser: the game's own frame textures decoded at run time from data\\tw_cars.bin,
read only).

Each panel is a screen at its shape, pitch 0: every pixel's ray through the game's camera (0x54BAE0 + 0x54BE40 as
winreach_sim.h replicates it; Hor+), a schematic street panorama by azimuth / elevation, and everything past the azimuth
4:3 shows at its own pan end (at this pitch) hatched red: "outside the level". Then the frame (Stretch Panes) over it.
Columns: v3.63.2 at yaw -1 | v3.63.3 at yaw -1, 0, +1 | v3.63.2 at yaw +1.

Usage: py -3.10 tools/wr3633_mockup.py OUT.png [GAME_DATA_DIR]
"""
import json
import os
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import wp363_mockup as wp  # noqa: E402  (textures, dump, raster)

DUMP = os.path.join(HERE, 'out', 'wr3633_dump.exe')
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, 'wp3633_window_reach.png')
PH = 168


def cam(w, h, yaw, mode):
    r = subprocess.run([DUMP, str(w), str(h), '%.4f' % yaw, '0', mode], capture_output=True, text=True)
    return json.loads(r.stdout)


def street(pw, ph, c):
    d, s, u = (np.array(c[k]) for k in ('dir', 'side', 'up'))
    nx = (np.arange(pw) + 0.5) / pw * 2.0 - 1.0
    ny = 1.0 - (np.arange(ph) + 0.5) / ph * 2.0
    tx, ty = np.meshgrid(nx * c['S'] * c['t'], ny * c['tv'])
    r = d[None, None, :] + tx[..., None] * s[None, None, :] + ty[..., None] * u[None, None, :]
    az = np.degrees(np.arctan2(-r[..., 2], r[..., 0]))
    el = np.degrees(np.arctan2(r[..., 1], np.hypot(r[..., 0], r[..., 2])))
    img = np.zeros((ph, pw, 3), np.float32)
    img[:] = (0.42, 0.45, 0.48)                                   # sky
    bh = 9.0 + 5.0 * np.sin(np.radians(az) * 7.0) ** 2            # roof line by azimuth
    bld = el < bh
    img[bld] = (0.36, 0.30, 0.26)                                 # brick
    win = bld & ((az % 4.0) > 1.2) & ((az % 4.0) < 2.8) & ((el % 4.0) > 1.0) & ((el % 4.0) < 3.0) & (el > -8.0) & (el < bh - 1.5)
    img[win] = (0.16, 0.17, 0.19)
    grd = el < -9.0
    img[grd] = (0.30, 0.30, 0.29)                                 # the street
    lane = grd & ((az % 10.0) < 0.6)
    img[lane] = (0.55, 0.55, 0.50)
    tick = (np.abs(az % 15.0) < 0.35) & (el < -14.0)              # a mark every 15 deg of azimuth
    img[tick] = (0.85, 0.80, 0.30)
    lim_l, lim_r = c['ref_here']
    out = (az > lim_r) | (az < -lim_l)                            # past what 4:3 shows: outside the level
    hatch = ((np.arange(pw)[None, :] + np.arange(ph)[:, None]) % 10) < 4
    img[out] = img[out] * 0.35 + np.array((0.75, 0.05, 0.05)) * 0.65
    img[out & hatch] = (0.95, 0.15, 0.15)
    return np.clip(img, 0, 1), float(np.max(np.where(out, 1, 0)))


def panel(w, h, yaw, mode, glass, posts):
    c = cam(w, h, yaw, mode)
    pw = int(round(PH * w / h))
    img, _ = street(pw, PH, c)
    d = wp.dump(w, h, yaw)
    S = d['S']
    kx, ky = pw / (512.0 * S), PH / 448.0
    g = d['glass']
    for t in range(0, len(g), 3):
        wp.raster(img, g[t:t + 3], glass, kx, ky, pw)
    for q in d['posts']:
        wp.raster(img, [q[0], q[1], q[2]], posts, kx, ky, pw, 256.0, 128.0)
        wp.raster(img, [q[0], q[2], q[3]], posts, kx, ky, pw, 256.0, 128.0)
    return Image.fromarray((img * 255).astype(np.uint8)), c


def main():
    glass, posts = wp.textures()
    rows = [('4:3 (1920x1440): the stock view (not armed: k = 1)', 1920, 1440),
            ('16:9 (2560x1440)', 2560, 1440), ('21:9 (3440x1440)', 3440, 1440), ('32:9 (5120x1440): the user\'s', 5120, 1440)]
    cols = [(-1.0, 'Full', 'v3.63.2'), (-1.0, 'Match', 'v3.63.3'), (0.0, 'Match', 'v3.63.3'), (1.0, 'Match', 'v3.63.3'),
            (1.0, 'Full', 'v3.63.2')]
    gap, top = 12, 40
    built = []
    for (title, w, h) in rows:
        built.append((title, [panel(w, h, y, m, glass, posts) + (y, m, tag) for (y, m, tag) in cols]))
    W = max(sum(p[0].width for p in ps) + gap * (len(ps) + 1) for (_, ps) in built)
    H = sum(PH + top + gap for _ in built) + 64
    sheet = Image.new('RGB', (W, H), (24, 24, 28))
    dr = ImageDraw.Draw(sheet)
    dr.text((gap, 8), 'v3.63.3 WP3633: the street behind Room 302\'s window at the pan ends, pitch 0. Red hatch = past the farthest '
            'azimuth 4:3 shows at its own pan end (outside the level). Street rays through the game\'s camera (src/winreach_sim.h, '
            'tools/out/wr3633_dump.exe); frame = Stretch Panes (src/winpanes_sim.h), real frame textures; schematic street.',
            fill=(230, 230, 230))
    dr.text((gap, 24), 'Columns: v3.63.2 yaw -1 | v3.63.3 yaw -1 | v3.63.3 yaw 0 | v3.63.3 yaw +1 | v3.63.2 yaw +1. '
            'v3.63.3 turns the street k x 47.5 deg (the frame pans as before); the yellow street marks are every 15 deg.',
            fill=(200, 200, 200))
    y = 46
    for (title, ps) in built:
        k = [p[1]['k'] for p in ps if p[3] == 'Match'][0]
        dr.text((gap, y + 4), '%s: k %.3f, the street turns +-%.1f deg (stock 47.5)' % (title, k, k * 47.5), fill=(220, 220, 160))
        x = gap
        for (pim, c, yaw, mode, tag) in ps:
            sheet.paste(pim, (x, y + top - 18))
            side = 0 if yaw < 0 else 1
            note = '%s %+.0f: %.1f deg (4:3 %.1f)' % (tag, yaw, c['reach'][side], c['ref_here'][side])
            if yaw == 0:
                note = '%s yaw 0' % tag
            dr.text((x + 3, y + top - 16), note, fill=(255, 255, 255))
            x += pim.width + gap
        y += PH + top + gap
    sheet.save(OUT)
    print(OUT, sheet.size)


if __name__ == '__main__':
    main()
