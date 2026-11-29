r"""v3.62 TS362 (USER_FEEDBACK_v361 Issues 3 and 4): Thermal Vision's footprints behind see-through models, and their play
clock. A mockup sheet from the dll's own numbers.

The prints are the dll's atlas (test\thermal_sim_test.exe --atlas <file>, exactly src\thermal_sim.h TpaBuild), stamped as
tools\ts361_prints_mockup.py does (Henry's boots, TP_STEP apart, ages across TP_LIFE_S of src\screenfx.inc), on Thermal
Vision's cold floor (THERM_COLD_*), then seen through a simple camera (looking down the walk at about 30 degrees).
Row 1, a walk that goes on behind a fence (a wire mesh: its wires drawn, its gaps not) and behind a solid wall:
  v3.61  every print whose ray from the eye crosses the fence's collision is not drawn at all (TpBlocked), even where the
         camera sees it through the gaps or above the fence;
  v3.62  the scene's depth decides (TpPrintShown: the depth is the scene's in every heat frame): the wires hide the prints
         pixel by pixel, the gaps show them;
  v3.62  a solid wall still hides them (its depth is drawn).
Row 2, one print over 32 s of real time with a pause from 6 s to 20 s (the shaded span):
  v3.61  it ages on the real clock: it is gone soon after the pause;
  v3.62  it ages on the play clock (TpClockRuns: phase 2 stands): it fades on from where it was.
usage: test\build_thermal_test.cmd, then
       test\out\thermal_sim_test.exe --atlas <dir>\atlas.bin
       py -3.10 tools\ts362_prints_mockup.py <dir>\atlas.bin [out.png]   (needs numpy + PIL)
"""
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import ts361_prints_mockup as ts361  # noqa: E402  (load, consts, Sheet: the v3.61 stamp)

PAUSE = (6.0, 20.0)  # the pause in row 2 (real seconds)


def topdown(S, info, C, shape, n_prints, ppu, W, H, z0):
    """The walk seen from straight above, going away from the camera (+z, up the buffer): the oldest print is the nearest
    (z small), the newest the farthest."""
    life, step = C['TP_LIFE_S'], C['TP_STEP']
    art = info['art']
    side_d, toe = art[shape][5], art[shape][4]
    buf = np.zeros((H, W, 3), np.float32) + S.floor
    prints = []
    for i in range(n_prints):
        z = z0 + i * step  # world units ahead of the camera's foot
        age = 0.5 * life * (n_prints - 1 - i) / max(1, n_prints)  # the newest (far) fresh, the nearest half faded
        s = 1 if i % 2 == 0 else -1
        th = math.radians(toe)
        fx, fy = math.sin(th) * s, -math.cos(th)  # forward = up the buffer (-y), turned out toward its side
        cx = W / 2.0 + s * side_d * ppu
        cy = H - (z - z0) * ppu - 40
        S.stamp(buf, ppu, cx, cy, fx, fy, s, shape, 1.0, age / life)
        prints.append((z, age))
    return buf, prints


def perspective(buf, ppu, z0, W, H, out_w, out_h, cam_h, horizon, focal):
    """Screen pixels below the horizon -> the floor point (x, z) -> the top-down buffer. Returns the picture and each
    pixel's floor depth z (inf above the horizon)."""
    ys, xs = np.mgrid[0:out_h, 0:out_w].astype(np.float32)
    dy = ys - horizon
    with np.errstate(divide='ignore', invalid='ignore'):
        zc = np.where(dy > 0.5, focal * cam_h / dy, np.inf)  # distance along the floor from the camera
    xw = (xs - out_w / 2.0) * zc / focal
    tx = W / 2.0 + xw * ppu
    ty = H - 40 - (zc - z0) * ppu
    ok = np.isfinite(zc) & (tx >= 0) & (tx < W - 1) & (ty >= 0) & (ty < H - 1)
    pic = np.zeros((out_h, out_w, 3), np.float32) + buf[0, 0]  # (the floor everywhere: no seam at the buffer's edge)
    ix, iy = np.clip(tx, 0, W - 2).astype(int), np.clip(ty, 0, H - 2).astype(int)
    pic[ok] = buf[iy[ok], ix[ok]]
    return pic, zc


def floor_only(buf, ppu, z0, W, H, out_w, out_h, cam_h, horizon, focal):
    return perspective(np.zeros_like(buf) + buf[0, 0], ppu, z0, W, H, out_w, out_h, cam_h, horizon, focal)[0]


def blocker(out_w, out_h, cam_h, horizon, focal, zf, height):
    """The plane z = zf from the floor up to height: which pixels it covers, and its own (x, up) there."""
    ys, xs = np.mgrid[0:out_h, 0:out_w].astype(np.float32)
    y_floor = horizon + focal * cam_h / zf
    y_top = horizon + focal * (cam_h - height) / zf
    cover = (ys <= y_floor) & (ys >= y_top)
    up = (y_floor - ys) * zf / focal
    xw = (xs - out_w / 2.0) * zf / focal
    return cover, xw, up


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 1
    atlas, info = ts361.load(sys.argv[1])
    out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(os.path.dirname(os.path.dirname(HERE)), 'ts362_prints_mockup.png')
    C = ts361.consts()
    floor = np.array([C['THERM_COLD_R'], C['THERM_COLD_G'], C['THERM_COLD_B']], np.float32)
    life = C['TP_LIFE_S']
    S = ts361.Sheet(atlas, info, floor)
    shape = 1  # Henry's boots
    ppu, Wt, Ht, z0 = 1.6, 300, 1100, 150.0
    td, _ = topdown(S, info, C, shape, 14, ppu, Wt, Ht, z0)
    pw, ph = 460, 330
    cam_h, horizon, focal = 210.0, 51.0, 195.0  # the floor from z 150 (the panel's bottom) to the far end of the walk
    base, zc = perspective(td, ppu, z0, Wt, Ht, pw, ph, cam_h, horizon, focal)
    bare = floor_only(td, ppu, z0, Wt, Ht, pw, ph, cam_h, horizon, focal)
    zf, fence_h, wall_h = 300.0, 110.0, 180.0
    cover, xw, up = blocker(pw, ph, cam_h, horizon, focal, zf, fence_h)
    wall, _, _ = blocker(pw, ph, cam_h, horizon, focal, zf, wall_h)
    z_over = zf * cam_h / (cam_h - fence_h)  # beyond this the eye's ray to the floor passes over the fence (and its hull)
    # the fence's wires: a diamond mesh 22 u, wires 2.2 u thick (drawn: depth), the gaps nothing (alpha 0: no depth)
    a = np.mod(xw + up, 22.0)
    b = np.mod(xw - up, 22.0)
    wire = cover & ((a < 2.2) | (b < 2.2) | (up < 3.0) | (up > fence_h - 4.0))
    wire_c = floor * 0.55 + np.array([0.06, 0.06, 0.10], np.float32)
    wall_c = floor * 0.78
    # v3.61: a print is gone where its collision ray crosses the fence's hull (zf < z < z_over): those floor pixels show the
    # bare floor (the prints there are skipped whole), then the fence's wires
    p361 = np.where(((zc > zf) & (zc < z_over))[..., None], bare, base)
    p361[wire] = wire_c
    p362 = base.copy()
    p362[wire] = wire_c
    pwall = base.copy()
    pwall[wall] = wall_c  # (drawn with depth: every print behind it hidden)
    # row 2: the fade timeline
    times = np.arange(0.0, 32.01, 2.0)

    def play_age(t):
        if t < PAUSE[0]:
            return t
        if t < PAUSE[1]:
            return PAUSE[0]
        return t - (PAUSE[1] - PAUSE[0])

    cellw, cellh, zoom = 74, 120, 1.55
    strip_w = cellw * len(times)
    W = max(3 * pw + 4 * 20, strip_w + 220)
    H = 40 + ph + 40 + 2 * (cellh + 30) + 70
    canvas = np.zeros((H, W, 3), np.float32) + np.array([0.05, 0.05, 0.08], np.float32)
    x = 20
    for p in (p361, p362, pwall):
        canvas[40:40 + ph, x:x + pw] = p
        x += pw + 20
    y2 = 40 + ph + 50
    for r, (label, age_of) in enumerate((("v3.61", lambda t: t), ("v3.62", play_age))):
        yy = y2 + r * (cellh + 30)
        strip = np.zeros((cellh, strip_w, 3), np.float32) + floor
        for i, t in enumerate(times):
            age = age_of(t)
            if age <= life:
                S.stamp(strip, zoom, i * cellw + cellw / 2.0, cellh / 2.0, 0.0, -1.0, 1, shape, 1.0, age / life)
        for i, t in enumerate(times):
            if PAUSE[0] <= t < PAUSE[1]:
                strip[:, i * cellw:(i + 1) * cellw] = strip[:, i * cellw:(i + 1) * cellw] * 0.8 + np.array([0.10, 0.10, 0.12])
        canvas[yy:yy + cellh, 200:200 + strip_w] = strip
    img = Image.fromarray((np.clip(canvas, 0, 1) * 255 + 0.5).astype(np.uint8))
    d = ImageDraw.Draw(img)
    try:
        font = ImageFont.truetype('arial.ttf', 16)
        small = ImageFont.truetype('arial.ttf', 13)
    except OSError:
        font = small = ImageFont.load_default()
    titles = ("v3.61: behind the fence's collision: not drawn", "v3.62: the fence's gaps show them, its wires hide them",
              "v3.62: a solid wall still hides them")
    x = 20
    for t in titles:
        d.text((x, 14), t, fill=(215, 215, 230), font=font)
        x += pw + 20
    d.text((20, y2 - 34), "One print over 32 s of real time (a sample every 2 s); the pause from %.0f s to %.0f s is shaded; it lives "
           "%.0f s of play (TP_LIFE_S)" % (PAUSE[0], PAUSE[1], life), fill=(215, 215, 230), font=font)
    for r, label in enumerate(("v3.61: the real clock", "v3.62: the play clock")):
        d.text((20, y2 + r * (cellh + 30) + cellh / 2 - 8), label, fill=(215, 215, 230), font=font)
    for i, t in enumerate(times):
        d.text((200 + i * cellw + 22, y2 + 2 * (cellh + 30) - 24), '%2.0f s' % t, fill=(160, 160, 190), font=small)
    d.text((20, H - 26), "Thermal Vision footprints (v3.62 TS362): Henry's boots from the dll's atlas, the walk going away from the "
           "camera (the newest print the farthest); a mockup, not a game capture", fill=(160, 160, 190), font=small)
    img.save(out)
    print('wrote', out, img.size)
    return 0


if __name__ == '__main__':
    sys.exit(main())
