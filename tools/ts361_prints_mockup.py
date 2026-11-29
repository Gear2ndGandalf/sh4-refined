r"""v3.61 TS361 (QA 8): Thermal Vision's footprints drawn as the body part that made them, a mockup sheet.

The picture is the dll's own atlas: test\thermal_sim_test.exe --atlas <file> writes the atlas exactly as
src\thermal_sim.h TpaBuild makes it at run time (base level, BGRA) and <file>.txt (each shape's rect, toe-out and side,
each gait's shape / scale / step). Each print is sampled from its cell as screenfx.inc TpDrawTex draws its quad: the
print's frame (TpShapeToWorld: a along the step, b out from the walking line, mirrored by its side), the two fade levels
around its age cross-faded (TpaLevelMix), added over the cold world (THERM_COLD_* of screenfx.inc: Thermal Vision's navy
floor). Rows: each walker; left: a walk, the oldest print on the left (TP_LIFE_S); right: one left / right pair close up,
fresh and half-faded (6 s). Seen from straight above (the game's camera looks down at an angle).
usage: test\build_thermal_test.cmd, then
       test\out\thermal_sim_test.exe --atlas atlas.bin
       py -3.10 tools\ts361_prints_mockup.py atlas.bin [out.png]   (needs numpy + PIL)
"""
import math
import os
import re
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(os.path.dirname(HERE), 'src')

TPS = ['oval', 'boot', 'heel', 'bare', 'hand', 'paw', 'smear', 'wheel']


def consts():
    txt = open(os.path.join(SRC, 'screenfx.inc'), encoding='utf-8', errors='replace').read()
    return {m.group(1): float(m.group(2)) for m in re.finditer(r'#define\s+((?:TP|THERM)_\w+)\s+([-0-9.]+)f?', txt)}


def load(path):
    raw = np.fromfile(path, dtype=np.uint8)
    info = {'art': {}, 'gait': {}}
    for line in open(path + '.txt'):
        v = line.split()
        if v[0] == 'atlas':
            info['W'], info['H'], info['cell'], info['levels'], info['n'] = map(int, v[1:6])
        elif v[0] == 'art':
            info['art'][int(v[1])] = tuple(map(float, v[2:8]))  # a0 a1 b0 b1 toe side
        elif v[0] == 'gait':
            info['gait'][int(v[1])] = (int(v[2]), float(v[3]), float(v[4]))  # shape scale step
    img = raw.reshape(info['H'], info['W'], 4).astype(np.float32) / 255.0  # B G R A
    rgb = img[:, :, [2, 1, 0]]
    return rgb, info


def level_mix(u, levels):  # thermal_sim.h TpaLevelMix
    u = min(max(u, 0.0), 1.0)
    x = u * levels
    k = min(int(x), levels - 1)
    x = min(x - k, 1.0)
    if k + 1 < levels:
        return [(k, 1.0 - x), (k + 1, x)]
    return [(k, 1.0 - x)]


class Sheet:
    def __init__(self, atlas, info, floor):
        self.A, self.info = atlas, info
        self.cell = info['cell']
        self.floor = floor

    def cell_sample(self, shape, level, tx, ty):  # bilinear (LINEAR, CLAMP to the cell: its border is empty)
        c = self.cell
        tx = np.clip(tx, 0, c - 1.001)
        ty = np.clip(ty, 0, c - 1.001)
        x0, y0 = np.floor(tx).astype(int), np.floor(ty).astype(int)
        fx, fy = (tx - x0)[..., None], (ty - y0)[..., None]
        ox, oy = level * c, shape * c
        A = self.A
        p00 = A[oy + y0, ox + x0]
        p10 = A[oy + y0, ox + x0 + 1]
        p01 = A[oy + y0 + 1, ox + x0]
        p11 = A[oy + y0 + 1, ox + x0 + 1]
        return (p00 * (1 - fx) + p10 * fx) * (1 - fy) + (p01 * (1 - fx) + p11 * fx) * fy

    def stamp(self, buf, ppu, cx, cy, fx, fy, side, shape, sc, u):
        """One print at canvas px (cx, cy) (world units x ppu), forward (fx, fy) on the canvas, as TpDrawTex's quad."""
        a0, a1, b0, b1 = self.info['art'][shape][:4]
        ox, oy = -fy * side, fx * side  # TpShapeToWorld: out = side x (-fz, fx)
        corners = [(a, b) for a in (a0, a1) for b in (b0, b1)]
        xs = [cx + (a * fx + b * ox) * sc * ppu for a, b in corners]
        ys = [cy + (a * fy + b * oy) * sc * ppu for a, b in corners]
        X0, X1 = max(0, int(min(xs)) - 1), min(buf.shape[1], int(max(xs)) + 2)
        Y0, Y1 = max(0, int(min(ys)) - 1), min(buf.shape[0], int(max(ys)) + 2)
        if X1 <= X0 or Y1 <= Y0:
            return
        yy, xx = np.mgrid[Y0:Y1, X0:X1].astype(np.float32) + 0.5
        dx, dy = (xx - cx) / (sc * ppu), (yy - cy) / (sc * ppu)
        a = dx * fx + dy * fy
        b = dx * ox + dy * oy
        inside = (a >= a0) & (a <= a1) & (b >= b0) & (b <= b1)
        tx = (a - a0) / (a1 - a0) * self.cell - 0.5
        ty = (b - b0) / (b1 - b0) * self.cell - 0.5
        add = np.zeros((Y1 - Y0, X1 - X0, 3), np.float32)
        for lv, w in level_mix(u, self.info['levels']):
            if w > 0.004:
                add += w * self.cell_sample(shape, lv, tx, ty)
        buf[Y0:Y1, X0:X1] += add * inside[..., None]


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 1
    atlas, info = load(sys.argv[1])
    out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(os.path.dirname(os.path.dirname(HERE)), 'ts361_prints_mockup.png')
    C = consts()
    floor = np.array([C['THERM_COLD_R'], C['THERM_COLD_G'], C['THERM_COLD_B']], np.float32)
    life, step = C['TP_LIFE_S'], C['TP_STEP']
    S = Sheet(atlas, info, floor)
    g = info['gait']
    art = info['art']
    side_of = {s: art[s][5] for s in art}
    toe_of = {s: art[s][4] for s in art}
    # (label, shape, scale, step, side distance, pattern): pattern 'lr' alternate sides, 'both' two tracks each step,
    # 'mid' on the line, 'paws' fore and hind pairs
    rows = [
        ("Henry: boots (a treaded sole and a separate heel)", 1, 1.0, step, side_of[1], 'lr'),
        ("Eileen (and escort Eileen, Cynthia): heeled shoes (the sole under ball and toes, the heel's tip)", 2, 1.0, step, side_of[2], 'lr'),
        ("Walter: shoes (x%.2f); the Patient x%.2f" % (g[0x10][1], g[0x11][1]), g[0x10][0], g[0x10][1], g[0x10][2], side_of[1], 'lr'),
        ("Gum Head: bare feet (heel, outer arch, ball, five toes)", g[0x07][0], g[0x07][1], g[0x07][2], side_of[3], 'lr'),
        ("Twin Victim: hands, it walks on them (palm, finger joints, thumb; x%.1f)" % g[0x08][1], g[0x08][0], g[0x08][1], g[0x08][2], side_of[4], 'lr'),
        ("Sniffer Dog: paws, four (pad, toe pads, claws; x%.2f)" % g[0x0A][1], g[0x0A][0], g[0x0A][1], g[0x0A][2], side_of[5], 'paws'),
        ("Tremer: its belly, a streaked smear its body's width", g[0x09][0], g[0x09][1], g[0x09][2], 0.0, 'mid'),
        ("Wheelchair: both wheels' treaded tracks", g[0x06][0], g[0x06][1], g[0x06][2], side_of[7], 'both'),
        ("a walking type the table does not know: the old oval", 0, 1.0, step, side_of[0], 'lr'),
    ]
    ppu, zoom = 1.15, 2.6
    walk_w = 1080
    W = walk_w + 640
    heights = []
    for r in rows:
        a0, a1, b0, b1 = art[r[1]][:4]
        half = (abs(r[4]) + max(abs(b0), abs(b1), abs(a0), abs(a1)) * r[2] * 0.75) * ppu
        hz = max(abs(b0), abs(b1)) * r[2] * zoom * 1.9
        heights.append(int(max(2 * half, 2 * hz + 20, 150)) + 34)
    H = sum(heights) + 60
    buf = np.zeros((H, W, 3), np.float32) + floor
    try:
        font = ImageFont.truetype('arial.ttf', 17)
        small = ImageFont.truetype('arial.ttf', 14)
    except OSError:
        font = small = ImageFont.load_default()
    labels = []
    y = 10
    for (label, shape, sc, stp, sd, pat), h in zip(rows, heights):
        labels.append((20, y, label, font))
        cy = y + 34 + (h - 34) / 2.0
        # the walk: walking right; the newest print at the right; ages from 0 to TP_LIFE_S across the row
        n = int((walk_w - 120) / (stp * ppu)) + 1
        toe = toe_of[shape]
        for i in range(n):
            x = walk_w - 60 - i * stp * ppu
            age = life * i / max(1, n - 1)
            u = age / life
            if pat == 'mid':
                S.stamp(buf, ppu, x, cy, 1.0, 0.0, 1, shape, sc, u)
            elif pat == 'both':
                for s in (1, -1):
                    S.stamp(buf, ppu, x, cy + s * sd * ppu, 1.0, 0.0, s, shape, sc, u)
            elif pat == 'paws':  # the fore paws a step ahead of the hind ones, left / right alternating
                s = 1 if i % 2 == 0 else -1
                S.stamp(buf, ppu, x, cy + s * sd * 1.6 * ppu, 1.0, 0.0, s, shape, sc, u)
                S.stamp(buf, ppu, x - 0.45 * stp * ppu, cy - s * sd * 1.6 * ppu, 1.0, 0.0, -s, shape, sc, u)
            else:
                s = 1 if i % 2 == 0 else -1
                th = math.radians(toe)  # TpToeOut: turned out toward its side
                fx, fy = math.cos(th), math.sin(th) * s
                S.stamp(buf, ppu, x, cy + s * sd * ppu, fx, fy, s, shape, sc, u)
        # the close-up: a left / right pair, fresh and half-faded
        for j, (u, tag) in enumerate(((0.0, 'fresh'), (0.5, 'half-faded (%.0f s)' % (0.5 * life)))):
            px = walk_w + 70 + j * 290
            a0, a1, b0, b1 = art[shape][:4]
            gap = max(abs(b0), abs(b1)) * sc * zoom * 0.95 + 4  # each print's outer half clear of the other
            for s in (1, -1):
                S.stamp(buf, zoom, px + 110, cy + s * gap, 1.0, 0.0, s, shape, sc, u)
            labels.append((px + 30, y + 14, tag, small))
        y += h
    labels.append((20, H - 30, "Thermal Vision footprints (v3.61 TS361): each print the body part that made it; walking right, oldest on the "
                   "left (%.0f s); right: a left / right pair close up" % life, small))
    img = Image.fromarray((np.clip(buf, 0, 1) * 255 + 0.5).astype(np.uint8))
    d = ImageDraw.Draw(img)
    for x, yy, t, f in labels:
        d.text((x, yy), t, fill=(215, 215, 230), font=f)
    d.line([(walk_w + 20, 0), (walk_w + 20, H - 40)], fill=(70, 70, 110), width=1)
    img.save(out)
    print('wrote', out, img.size)
    return 0


if __name__ == '__main__':
    sys.exit(main())
