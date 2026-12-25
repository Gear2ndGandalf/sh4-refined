"""v3.86 PV: bakes <picture>.depth: how far each pixel of a still preview picture is, so the Fog rows show on it.

The file is src\\pvdepth_sim.h's (pvlayer_sim.h kind 4): the picture's own stamp, her view depth, the camera, the lamps' light on the
game's 17 x 12 light grid, and one depth code per pixel. The depths come from planes measured on the picture (SCENES below), her body
from <picture>.heat and the ghost from <picture>.cold. Needs numpy (this PC: py -3.10).

    py -3.10 tools\\bake_pvdepth.py <picture.dds> [out.depth]        (the scene is found by the picture's size and MD5)
    py -3.10 tools\\bake_pvdepth.py <picture.dds> --view depth.png   (also writes a grey view of the depths; needs PIL)

Writes the .depth file only. Check it with tools\\pvlayer_check.py <picture.dds> --expect depth and test\\build_pvdepth_test.cmd."""
import hashlib
import math
import os
import struct
import sys
import zlib

import numpy as np

W0, W1, CODES = 60.0, 20000.0, 1024
GRID_COLS, GRID_ROWS = 17, 12


def layer(path, kind, w, h, stamp):
    """a .heat / .spirit / .cold file -> (h, w, 3) RGB (runs 0) and its literal mask; None when it is not this picture's"""
    if not os.path.exists(path):
        return None
    d = open(path, 'rb').read()
    magic, ver, k, lw, lh, st, ln, crc = struct.unpack_from('<8I', d, 0)
    if (magic, ver, k, lw, lh, st, ln) != (0x594C5650, 1, kind, w, h, stamp, len(d) - 32) or zlib.crc32(d[32:]) & 0xFFFFFFFF != crc:
        return None
    px, lit = np.zeros(w * h, np.uint32), np.zeros(w * h, bool)
    at = pix = 0
    at = 32
    while pix < w * h:
        r, l = struct.unpack_from('<2I', d, at)
        px[pix + r:pix + r + l] = np.frombuffer(d, '<u4', l, at + 8)
        lit[pix + r:pix + r + l] = True
        at += 8 + 4 * l
        pix += r + l
    px, lit = px.reshape(h, w), lit.reshape(h, w)
    return np.dstack([(px >> 16) & 255, (px >> 8) & 255, px & 255]).astype(np.uint8), lit


def segment(X, Y, x0, y0, x1, y1, t0, t1=None):
    """the mask of a straight bar from x0 y0 to x1 y1, t0 .. t1 pixels thick"""
    t1 = t0 if t1 is None else t1
    dx, dy = x1 - x0, y1 - y0
    f = np.clip(((X - x0) * dx + (Y - y0) * dy) / float(dx * dx + dy * dy), 0, 1)
    return np.hypot(X - (x0 + f * dx), Y - (y0 + f * dy)) <= 0.5 * (t0 + (t1 - t0) * f)


def polygon(X, Y, pts):
    inside = np.zeros(X.shape, bool)
    for (xa, ya), (xb, yb) in zip(pts, pts[1:] + pts[:1]):
        cross = (ya > Y) != (yb > Y)
        with np.errstate(divide='ignore', invalid='ignore'):
            inside ^= cross & (X < (xb - xa) * (Y - ya) / ((yb - ya) or 1e-9) + xa)
    return inside


def stock(X, Y, heat, cold, w, h):
    """South Ashfield station, 1280 x 360: Henry with a golf club, a victim by the far door, the fence left, the pillar right"""
    F, PW, HOR, FEET = 372.0, 590.0, 203.0, 358.0    # focal length (px), her depth, the horizon's and her soles' rows
    tan_y, pitch = 180.0 / F, -math.atan((HOR - 180.0) / F)
    down = (Y - 180.0) / F * math.cos(pitch) + math.sin(pitch)     # the world's down per unit of view depth
    eye = PW * ((FEET - 180.0) / F * math.cos(pitch) + math.sin(pitch))
    def base(y):                                     # the depth of the floor at row y
        return eye / ((y - 180.0) / F * math.cos(pitch) + math.sin(pitch))
    far, near = base(256.0), base(280.0)             # the far wall and the right recess' wall, by the rows of their bases
    roof = -near * ((80.0 - 180.0) / F * math.cos(pitch) + math.sin(pitch))  # the ceiling over the camera, by the recess' top (row 80)
    with np.errstate(divide='ignore'):
        floor = np.where(down > 1e-4, eye / np.maximum(down, 1e-4), 1e9)
        ceil = np.where(down < -1e-4, roof / np.maximum(-down, 1e-4), 1e9)
    t = np.clip((X - 648.0) / 32.0, 0, 1)            # the short side wall between them (x 648 .. 680): 1 / depth runs straight
    wall = 1.0 / ((1 - t) / far + t / near)
    d = np.minimum(np.minimum(floor, ceil), wall)
    # the low wall and the fence on it: a plane from x 305 (its corner) to its end at x 481, by the rows of its base; flat left of it
    wa, wb = base(360.0), base(287.0)
    fence = 1.0 / (1 / wa + (1 / wb - 1 / wa) * (np.clip(X, 305, 481) - 365.0) / (480.0 - 365.0))
    top = np.where(X < 305, 245.0, 245.0 - 21.0 * (X - 305.0) / 176.0)
    d = np.where((X <= 481) & (Y >= top), np.minimum(floor, fence), d)
    bars = np.zeros(X.shape, bool)
    for b in ((0, 214, 312, 214, 9), (312, 214, 481, 212, 9, 4),                        # the beam on the wall
              (36, 0, 16, 210, 10), (52, 0, 38, 210, 9), (128, 0, 98, 360, 7), (198, 15, 177, 360, 5),  # posts, the leaning poles
              (297, 0, 288, 212, 9), (321, 0, 312, 212, 8), (404, 48, 403, 212, 6), (457, 92, 454, 212, 5), (480, 116, 479, 214, 4),
              (300, 216, 303, 245, 7), (293, 216, 295, 245, 5), (87, 218, 87, 246, 6), (382, 215, 382, 236, 3), (430, 214, 430, 230, 3),
              (459, 214, 459, 227, 2), (475, 213, 475, 224, 2),
              (36, 183, 278, 187, 6), (320, 187, 480, 202, 5, 3), (344, 0, 481, 118, 5, 3), (326, 6, 481, 126, 5, 3),  # rails
              (278, 12, 120, 124, 4), (186, 94, 270, 166, 4), (160, 92, 50, 166, 4), (330, 26, 366, 104, 3), (366, 118, 325, 170, 4),
              (400, 72, 370, 110, 3), (370, 120, 397, 188, 3), (458, 100, 470, 156, 2), (470, 160, 479, 196, 2),
              (0, 52, 120, 55, 13, 12), (120, 55, 194, 72, 12, 3), (0, 306, 170, 300, 9), (170, 298, 205, 290, 6, 2),  # the planks on the poles
              (0, 27, 196, 16, 3), (0, 146, 190, 128, 3), (0, 176, 188, 150, 3), (0, 190, 190, 219, 3), (0, 205, 140, 219, 3)):
        bars |= segment(X, Y, *b)
    for bx, by, bw, bh in ((171, 86, 28, 17), (286, 6, 14, 14), (278, 174, 14, 15), (48, 174, 14, 14), (367, 112, 9, 17), (322, 174, 10, 14),
                           (330, 16, 8, 14), (398, 68, 7, 12), (396, 186, 7, 12)):   # the joints' plates
        bars |= (abs(X - bx) <= bw / 2.0) & (abs(Y - by) <= bh / 2.0)
    bars |= polygon(X, Y, [(400, 4), (463, 68), (460, 84), (400, 40)])             # the station's sign
    d = np.where(bars & (X <= 482), np.minimum(d, fence), d)
    # the pillar: its face runs away to the left (its frame's vanishing point: x 412), its left corner is round
    edge = np.interp(Y, [0, 60, 130, 250, 300, 360], [805, 814, 817, 819, 816, 811])
    pillar = 1.0 / ((np.maximum(X, 700) - 412.0) / (520.0 * (815.0 - 412.0))) + 45.0 * np.exp(-np.maximum(X - edge, 0) / 14.0)
    d = np.where(X >= edge, pillar, d)
    tube = (X >= 506) & (X <= 569) & (Y >= 124) & (Y <= 131)
    d = np.where(tube, np.minimum(d, far * 0.85), d)
    if cold is not None:
        d = np.where(cold[1], np.minimum(d, far * 0.94), d)
    club = segment(X, Y, 609, 258, 580, 343, 3.2) | (((X - 580) / 8.5) ** 2 + ((Y - 351) / 10.5) ** 2 <= 1)
    d = np.where(club, PW * 0.97, d)
    if heat is None:
        raise SystemExit('the picture has no .heat of its own: her body is not known')
    d = np.where(heat[0].max(axis=2) > 24, PW, d)
    lamps = ((537, 128, 115.0, 1.0, (1.0, 0.94, 0.86)), (625, 45, 42.0, 0.30, (1.0, 0.95, 0.9)), (265, 62, 70.0, 0.28, (0.95, 0.97, 1.0)),
             (790, 65, 45.0, 0.22, (1.0, 0.95, 0.9)))       # x y, the glow's radius, its strength, its colour
    return d, dict(pw=PW, tan_y=tan_y, pitch=pitch, eye=eye, foot=(645.0 / w, FEET / h), head=(641.0 / w, 145.0 / h), stage=2, lamps=lamps)


SCENES = {'78A3A70B': stock}   # the picture's MD5 (its first 8 digits)


def lamp_cells(lamps, w, h):
    """the light grid's cells (index = column x 12 + row; foglit_sim.h FogGridRowAt gives a row's height), near and far sums"""
    near, far = np.zeros((GRID_COLS * GRID_ROWS, 3), np.uint8), np.zeros((GRID_COLS * GRID_ROWS, 3), np.uint8)
    for c in range(GRID_COLS):
        for r in range(GRID_ROWS):
            y = ((r + (-0.25 if c & 1 else 0.25)) * 48.484848 - 266.66667 + 224.0) / 448.0 * h
            x = c / (GRID_COLS - 1.0) * w
            s = np.zeros(3)
            for lx, ly, rad, k, col in lamps:
                s += k * np.array(col) / (1.0 + ((x - lx) ** 2 + (y - ly) ** 2) / rad ** 2) ** 1.5
            near[c * GRID_ROWS + r] = np.clip(np.floor(92.0 * s + 0.5), 0, 230)
            far[c * GRID_ROWS + r] = np.clip(np.floor(80.0 * s + 0.5), 0, 230)
    return near, far


def ops(code):
    """the codes' words (pvdepth_sim.h PvdOps): 0 literal, 1 a run, 2 as the row above"""
    h, w = code.shape
    flat = code.ravel()
    n = flat.size
    same_above = np.zeros(n, bool)
    same_above[w:] = flat[w:] == flat[:-w]
    same_left = np.zeros(n, bool)
    same_left[1:] = flat[1:] == flat[:-1]
    def ends(flag):                                  # for each i: the first j >= i where flag is False
        idx = np.where(flag, n, np.arange(n))
        return np.minimum.accumulate(idx[::-1])[::-1]
    e_above, e_left = ends(same_above), ends(same_left)
    out, lit = [], []
    def flush():
        while lit:
            part = lit[:0x3FFF]
            out.append(len(part))
            out.extend(part)
            del lit[:0x3FFF]
    i = 0
    while i < n:
        a = min(int(e_above[i]) - i, 0x3FFF) if same_above[i] else 0
        r = min(int(e_left[i + 1] if i + 1 < n else n) - i, 0x3FFF)
        if a >= 2 or r >= 3:
            flush()
            if a >= r:
                out.append(2 << 14 | a)
                i += a
            else:
                out += [1 << 14 | r, int(flat[i])]
                i += r
        else:
            lit.append(int(flat[i]))
            i += 1
    flush()
    return struct.pack('<%dH' % len(out), *out)


def main(argv):
    args = [a for a in argv[1:] if not a.startswith('--')]
    view = None
    if '--view' in argv:
        view = argv[argv.index('--view') + 1]
        args.remove(view)
    if not args or len(args) > 2:
        print(__doc__)
        return 2
    pic = args[0]
    d = open(pic, 'rb').read()
    h, w = struct.unpack_from('<II', d, 12)
    tag, stamp = struct.unpack_from('<II', d, 32)
    if d[:4] != b'DDS ' or tag != 0x39355650 or not stamp:
        print('not an F7 picture with a stamp: %s' % pic)
        return 1
    md5 = hashlib.md5(d).hexdigest().upper()
    if md5[:8] not in SCENES:
        print('no planes are known for this picture (MD5 %s): add a scene to SCENES' % md5)
        return 1
    stem = pic[:-4] if pic.lower().endswith('.dds') else pic
    heat, cold = layer(stem + '.heat', 1, w, h, stamp), layer(stem + '.cold', 3, w, h, stamp)
    Y, X = np.mgrid[0:h, 0:w].astype(np.float64) + 0.5
    depth, s = SCENES[md5[:8]](X, Y, heat, cold, w, h)
    code = np.clip(np.floor(np.log(np.clip(depth, W0, W1) / W0) / math.log(W1 / W0) * (CODES - 1) + 0.5), 0, CODES - 1).astype(np.uint16)
    near, far = lamp_cells(s['lamps'], w, h)
    body = struct.pack('<I8fI6I', 0x31445650, s['pw'], s['tan_y'], s['pitch'], s['eye'], s['foot'][0], s['foot'][1], s['head'][0], s['head'][1],
                       s['stage'], 0, 0, 0, 0, 0, 0) + near.tobytes() + far.tobytes() + ops(code)
    out = args[1] if len(args) > 1 else stem + '.depth'
    data = struct.pack('<8I', 0x594C5650, 1, 4, w, h, stamp, len(body), zlib.crc32(body) & 0xFFFFFFFF) + body
    with open(out, 'wb') as f:
        f.write(data)
    print('%s: %dx%d, stamp %08X, %d bytes, depths %.0f .. %.0f, her %.0f, MD5 %s' % (out, w, h, stamp, len(data), depth.min(), depth.max(),
          s['pw'], hashlib.md5(data).hexdigest().upper()))
    if view:
        from PIL import Image
        Image.fromarray(np.clip((code.astype(float) - 250) / 400 * 255, 0, 255).astype(np.uint8)).save(view)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
