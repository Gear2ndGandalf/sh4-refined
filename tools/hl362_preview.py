# v3.62 HL362: the mock-ups of the Saint Medallion's ward and the Holy Candle's flame, rendered from the sim's own calls.
# test\out\holy_test.exe --dump (src\holy_sim.h, the same code the game runs) writes every triangle and sprite of each
# frame; this script projects them with the dump's camera and draws them as the game does: additive, the vertex colour
# sat(rgb x k) interpolated across each triangle, sprites from the FXX_SVATLAS cells' formulas (screenfx.inc SvAtlasTexel)
# with SvSprAdd's near fade and size rules, and Spirit Vision's two depth passes (behind her body: x 0.45, SV_HIDDEN).
# Usage: py -3.10 tools\hl362_preview.py OUTDIR   (writes hl362_medallion.gif, hl362_candle.gif, hl362_filters.png)
import math
import os
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
SANDBOX = os.path.dirname(HERE)
EXE = os.path.join(SANDBOX, 'test', 'out', 'holy_test.exe')
W, H, SS = 480, 360, 2          # the picture, supersampled 2 x 2
SV_HIDDEN = 0.45
NEAR0, NEAR1, SPR_MAXH = 60.0, 250.0, 0.80


def dump(what, secs, fps, path):
    subprocess.check_call([EXE, '--dump', what, str(secs), str(fps), path])
    frames, cam = [], None
    with open(path) as f:
        for line in f:
            t = line.split()
            if not t:
                continue
            if t[0] == 'CAM':
                cam = [float(x) for x in t[1:]]
            elif t[0] == 'F':
                frames.append({'t': float(t[1]), 'flare': float(t[2]), 'T': [], 'S': []})
            elif t[0] == 'T':
                frames[-1]['T'].append([float(x) for x in t[1:]])
            elif t[0] == 'S':
                frames[-1]['S'].append([float(x) for x in t[1:]])
    return cam, frames


class Cam:
    def __init__(self, cam, w, h):
        self.e = np.array(cam[0:3])
        tgt = np.array(cam[3:6])
        f = tgt - self.e
        self.f = f / np.linalg.norm(f)
        up = np.array([0.0, -1.0, 0.0])
        r = np.cross(up, self.f)
        self.r = r / np.linalg.norm(r)
        self.u = np.cross(self.f, self.r)
        self.w, self.h = w, h
        self.F = (h / 2.0) / math.tan(math.radians(cam[6]) / 2.0)

    def proj(self, p):
        d = np.asarray(p) - self.e
        z = d @ self.f
        x = d @ self.r
        y = d @ self.u
        return self.w / 2.0 + x / z * self.F, self.h / 2.0 - y / z * self.F, z

    def rays(self):
        ys, xs = np.mgrid[0:self.h, 0:self.w].astype(np.float64)
        dx = (xs + 0.5 - self.w / 2.0) / self.F
        dy = -(ys + 0.5 - self.h / 2.0) / self.F
        return dx, dy


def body_depth(cam, feet, radius=26.0, height=300.0):
    # the z-depth of a vertical cylinder (her body) per pixel, inf where the ray misses it (the hidden pass's stand-in)
    dx, dy = cam.rays()
    d = cam.f[None, None, :] + dx[..., None] * cam.r[None, None, :] + dy[..., None] * cam.u[None, None, :]
    o = cam.e - np.asarray(feet)
    a = d[..., 0] ** 2 + d[..., 2] ** 2
    b = 2 * (o[0] * d[..., 0] + o[2] * d[..., 2])
    c = o[0] ** 2 + o[2] ** 2 - radius * radius
    disc = b * b - 4 * a * c
    t = np.where(disc > 0, (-b - np.sqrt(np.maximum(disc, 0))) / (2 * a), np.inf)
    y = o[1] + t * d[..., 1]
    return np.where((disc > 0) & (y <= 0) & (y >= -height), t, np.inf)  # t is the z-depth (d's f component is 1)


def raster_tris(img, cam, tris, zbody):
    for tr in tris:
        P = [tr[0:3], tr[7:10], tr[14:17]]
        K = [tr[3], tr[10], tr[17]]
        C = [np.array(tr[4:7]), np.array(tr[11:14]), np.array(tr[18:21])]
        sx, sy, sz = [], [], []
        for p in P:
            x, y, z = cam.proj(p)
            sx.append(x), sy.append(y), sz.append(z)
        if min(sz) < 10.0:
            continue
        col = [np.clip(C[i] * min(max(K[i], 0.0), 1.0), 0, 1) for i in range(3)]
        x0, x1 = int(max(0, math.floor(min(sx)))), int(min(cam.w - 1, math.ceil(max(sx))))
        y0, y1 = int(max(0, math.floor(min(sy)))), int(min(cam.h - 1, math.ceil(max(sy))))
        if x0 > x1 or y0 > y1:
            continue
        ys, xs = np.mgrid[y0:y1 + 1, x0:x1 + 1].astype(np.float64)
        xs += 0.5
        ys += 0.5
        den = (sy[1] - sy[2]) * (sx[0] - sx[2]) + (sx[2] - sx[1]) * (sy[0] - sy[2])
        if abs(den) < 1e-9:
            continue
        b0 = ((sy[1] - sy[2]) * (xs - sx[2]) + (sx[2] - sx[1]) * (ys - sy[2])) / den
        b1 = ((sy[2] - sy[0]) * (xs - sx[2]) + (sx[0] - sx[2]) * (ys - sy[2])) / den
        b2 = 1.0 - b0 - b1
        m = (b0 >= 0) & (b1 >= 0) & (b2 >= 0)
        if not m.any():
            continue
        zf = 1.0 / (b0 / sz[0] + b1 / sz[1] + b2 / sz[2])
        wgt = np.where(zf <= zbody[y0:y1 + 1, x0:x1 + 1], 1.0, SV_HIDDEN) * m
        rgb = b0[..., None] * col[0] + b1[..., None] * col[1] + b2[..., None] * col[2]
        img[y0:y1 + 1, x0:x1 + 1] += rgb * wgt[..., None]


def fx_hash(a):  # screenfx.inc FxHash on uint32 arrays
    a = np.asarray(a, dtype=np.uint64) & 0xFFFFFFFF
    a ^= a >> 16
    a = (a * 0x7FEB352D) & 0xFFFFFFFF
    a ^= a >> 15
    a = (a * 0x846CA68B) & 0xFFFFFFFF
    a ^= a >> 16
    return a


def fx_rnd(a):
    return (fx_hash(a) & 0xFFFFFF).astype(np.float64) / 16777216.0


def fx_noise(x, y, seed):  # screenfx.inc FxValueNoise
    ix, iy = np.floor(x), np.floor(y)
    fx, fy = x - ix, y - iy
    sx, sy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
    ix, iy = ix.astype(np.int64), iy.astype(np.int64)
    x0, x1 = (ix * 73856093) & 0xFFFFFFFF, ((ix + 1) * 73856093) & 0xFFFFFFFF
    y0, y1 = (iy * 19349663) & 0xFFFFFFFF, ((iy + 1) * 19349663) & 0xFFFFFFFF
    a, b = fx_rnd(seed ^ x0 ^ y0), fx_rnd(seed ^ x1 ^ y0)
    c, d = fx_rnd(seed ^ x0 ^ y1), fx_rnd(seed ^ x1 ^ y1)
    return (a + (b - a) * sx) + ((c + (d - c) * sx) - (a + (b - a) * sx)) * sy


def sv_fbm(x, y, seed, octs):  # screenfx.inc SvFbm
    s = t = 0.0
    a = 0.5
    for o in range(octs):
        s = s + a * fx_noise(x, y, seed + o * 101)
        t += a
        x, y = x * 2.03 + 17.1, y * 2.03 + 9.7
        a *= 0.5
    return s / t


def mist_cell(cell):  # screenfx.inc SvAtlasTexel cells 5 / 6, the 64 x 64 texels of the atlas
    v, u = np.mgrid[0:64, 0:64].astype(np.float64)
    cu, cv = (u + 0.5) / 64.0, (v + 0.5) / 64.0
    cr = np.sqrt((cu - 0.5) ** 2 + (cv - 0.5) ** 2)
    edge = 1.0 - smooth(0.38, 0.5, cr)
    f = sv_fbm(cu * 3.5, cv * 3.5, 0x3157 + cell * 131, 4)
    lo = sv_fbm(cu * 1.6 + 4.0, cv * 1.6, 0x3158 + cell * 131, 2)
    rr = cr * (1.0 + 1.2 * (lo - 0.5) + 0.4 * (f - 0.5))
    return np.clip(0.95 * np.clip((f - 0.25) * 2.0, 0, 1) * (1.0 - smooth(0.05, 0.44, rr)) * edge, 0, 1)


MIST = {}


def cell_alpha(cell, du, dv):
    if cell in (5, 6):  # bilinear from the atlas texels
        if cell not in MIST:
            MIST[cell] = mist_cell(cell)
        t = MIST[cell]
        x = np.clip((du + 0.5) * 64.0 - 0.5, 0, 62.999)
        y = np.clip((dv + 0.5) * 64.0 - 0.5, 0, 62.999)
        x0, y0 = np.floor(x).astype(int), np.floor(y).astype(int)
        fx, fy = x - x0, y - y0
        return (t[y0, x0] * (1 - fx) * (1 - fy) + t[y0, x0 + 1] * fx * (1 - fy) + t[y0 + 1, x0] * (1 - fx) * fy +
                t[y0 + 1, x0 + 1] * fx * fy)
    cr = np.sqrt(du * du + dv * dv)
    edge = 1.0 - smooth(0.38, 0.5, cr)
    if cell == 9:
        a = np.exp(-((cr - 0.33) / 0.085) ** 2) + 0.12 * (1.0 - smooth(0.0, 0.4, cr))
    elif cell == 10:
        a = np.exp(-(cr / 0.05) ** 2) + 0.45 * np.exp(-(cr / 0.15) ** 2) + 0.15 * np.exp(-(cr / 0.30) ** 2)
    elif cell == 12:
        a = (np.exp(-(cr / 0.04) ** 2) + 0.2 * np.exp(-(cr / 0.14) ** 2) + 0.6 * np.exp(-np.abs(du) / 0.012) * np.exp(-np.abs(dv) / 0.15)
             + 0.6 * np.exp(-np.abs(dv) / 0.012) * np.exp(-np.abs(du) / 0.15))
    elif cell == 13:
        a = np.exp(-((cr - 0.40) / 0.022) ** 2) + 0.06 * (1.0 - smooth(0.0, 0.4, cr))
    else:
        s = 1.0 - smooth(0.0, 0.5, cr)
        a = s * s
    return np.clip(a * edge, 0, 1)


def smooth(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0, 1)
    return t * t * (3 - 2 * t)


def raster_sprs(img, cam, sprs, zbody, unit):
    for s in sprs:
        p, wr, rot, cell, rgb, a, minpx = s[0:3], s[3], s[4], int(s[5]), np.array(s[6:9]), s[9], s[10]
        x, y, z = cam.proj(p)
        if z < 10.0:
            continue
        dist = np.linalg.norm(np.asarray(p) - cam.e)
        a *= float(smooth(NEAR0, NEAR1, dist - wr))
        if a <= 0.004:
            continue
        rx = wr * cam.F / z
        if rx > SPR_MAXH * cam.h:
            rx = SPR_MAXH * cam.h
        elif rx < minpx * unit:
            rx = minpx * unit
        x0, x1 = int(max(0, x - 1.42 * rx)), int(min(cam.w - 1, x + 1.42 * rx))
        y0, y1 = int(max(0, y - 1.42 * rx)), int(min(cam.h - 1, y + 1.42 * rx))
        if x0 > x1 or y0 > y1:
            continue
        ys, xs = np.mgrid[y0:y1 + 1, x0:x1 + 1].astype(np.float64)
        qx, qy = (xs + 0.5 - x) / rx, (ys + 0.5 - y) / rx
        cs, sn = math.cos(rot), math.sin(rot)
        u, v = (qx * cs + qy * sn) * 0.5, (-qx * sn + qy * cs) * 0.5
        inside = (np.abs(u) <= 0.5) & (np.abs(v) <= 0.5)
        al = cell_alpha(cell, u, v) * inside
        wgt = np.where(z <= zbody[y0:y1 + 1, x0:x1 + 1], 1.0, SV_HIDDEN)
        img[y0:y1 + 1, x0:x1 + 1] += np.clip(rgb * a, 0, 1)[None, None, :] * (al * wgt)[..., None]


def line(img, cam, p, q, col, n=40):
    for i in range(n + 1):
        t = i / n
        x, y, z = cam.proj(np.asarray(p) * (1 - t) + np.asarray(q) * t)
        if z > 10 and 0 <= x < cam.w and 0 <= y < cam.h:
            img[int(y), int(x)] = np.maximum(img[int(y), int(x)], col)


def spirit_world(cam, feet, figure=True, candle=None):
    # Spirit Vision's black world of edge lines: a floor grid, her outline, a small candle's outline
    img = np.zeros((cam.h, cam.w, 3))
    g = np.array([0.10, 0.13, 0.18])
    for i in range(-6, 7):
        line(img, cam, (i * 150.0, 0, -900), (i * 150.0, 0, 900), g, 240)
        line(img, cam, (-900, 0, i * 150.0), (900, 0, i * 150.0), g, 240)
    if figure:
        o = np.array([0.30, 0.34, 0.42])
        for sx in (-26.0, 26.0):
            line(img, cam, (feet[0] + sx, 0, feet[2]), (feet[0] + sx, -250, feet[2]), o, 120)
        for i in range(48):
            a0, a1 = 2 * math.pi * i / 48, 2 * math.pi * (i + 1) / 48
            line(img, cam, (feet[0] + 22 * math.cos(a0), -280 + 22 * math.sin(a0), feet[2]),
                 (feet[0] + 22 * math.cos(a1), -280 + 22 * math.sin(a1), feet[2]), o, 4)
    if candle is not None:
        o = np.array([0.32, 0.30, 0.26])
        for sx in (-8.0, 8.0):
            line(img, cam, (candle[0] + sx, 0, candle[2]), (candle[0] + sx, -62, candle[2]), o, 40)
        line(img, cam, (candle[0] - 8, -62, candle[2]), (candle[0] + 8, -62, candle[2]), o, 10)
    return img


def soul_fire(img, cam, chest, unit):  # the player's own white-gold soul fire at bone 9 (spiritfire.inc; not this round's)
    raster_sprs(img, cam, [list(chest) + [34.0, 0.0, 0, 1.0, 0.92, 0.7, 0.35, 0.0],
                           list(chest) + [12.0, 0.0, 10, 1.0, 0.97, 0.9, 0.6, 2.0]], np.full((cam.h, cam.w), np.inf), unit)


def caption(im, lines, at='bl'):
    d = ImageDraw.Draw(im)
    y = im.height - 14 * len(lines) - 6 if at == 'bl' else 6
    for s in lines:
        d.rectangle([4, y - 1, 8 + 6 * len(s), y + 11], fill=(0, 0, 0))
        d.text((6, y), s, fill=(225, 225, 225))
        y += 14


def render(cam, frames, what, base_fn, label, feet=(0.0, 0.0, 0.0)):
    c = Cam(cam, W * SS, H * SS)
    zb = body_depth(c, feet)
    base = base_fn(c)
    out = []
    unit = c.h / 720.0
    for fr in frames:
        img = base.copy()
        if what == 'medal':
            soul_fire(img, c, (0.0, -248.0, 0.0), unit)
        raster_tris(img, c, fr['T'], zb)
        raster_sprs(img, c, fr['S'], zb, unit)
        im = Image.fromarray((np.clip(img, 0, 1) * 255 + 0.5).astype(np.uint8)).resize((W, H), Image.LANCZOS)
        caption(im, label(fr), 'bl')
        out.append(im)
    return out


def save_gif(frames, path, fps):
    pal = [f.convert('P', palette=Image.ADAPTIVE, colors=255) for f in frames]
    pal[0].save(path, save_all=True, append_images=pal[1:], duration=int(1000 / fps), loop=0, optimize=False)


def main():
    outdir = sys.argv[1] if len(sys.argv) > 1 else os.getcwd()
    tmp = os.path.join(SANDBOX, 'test', 'out')
    fps = 12
    cam, fr = dump('medal', 9.6, fps, os.path.join(tmp, 'hl362_medal.txt'))

    def lab_m(f):
        st = 'repelling a haunting (flare %.2f)' % f['flare'] if f['flare'] > 0.01 else 'worn, calm (a slow breath)'
        return ['v3.62 HL362 Saint Medallion ward, Spirit Vision: %s' % st,
                't %.2f s  |  holy_sim.h via holy_test --dump; behind her body x0.45' % f['t']]
    frames_m = render(cam, fr, 'medal', lambda c: spirit_world(c, (0, 0, 0)), lab_m)
    save_gif(frames_m, os.path.join(outdir, 'hl362_medallion.gif'), fps)
    her = (210.0, 0.0, 150.0)  # the player standing in the candle's mist (the dump's c.player)

    def lab_c(f):
        st = 'a ghost in its reach: disturbed (flare %.2f)' % f['flare'] if f['flare'] > 0.01 else 'calm (burn left 85 %)'
        return ['v3.62 HL362 Holy Candle, Spirit Vision: %s' % st,
                't %.2f s  |  mist out to its reach (400 u), parting round her; holy_sim.h via holy_test --dump' % f['t']]
    cam_c, fc = dump('candle', 6.0, fps, os.path.join(tmp, 'hl362_candle.txt'))
    frames_c = render(cam_c, fc, 'candle', lambda c: spirit_world(c, her, True, (0, 0, 0)), lab_c, her)
    save_gif(frames_c, os.path.join(outdir, 'hl362_candle_calm.gif'), fps)
    cam_g, fg = dump('candleghost', 6.5, fps, os.path.join(tmp, 'hl362_candleghost.txt'))
    frames_g = render(cam_g, fg, 'candle', lambda c: spirit_world(c, her, True, (0, 0, 0)), lab_c, her)
    save_gif(frames_g, os.path.join(outdir, 'hl362_candle_ghost.gif'), fps)
    # the filters sheet: one still per filter
    cam_h, fh = dump('heat', 2.0, fps, os.path.join(tmp, 'hl362_heat.txt'))
    sheet = Image.new('RGB', (W * 2 + 6, H * 2 + 6), (40, 40, 40))
    c = Cam(cam_h, W * SS, H * SS)  # close to the candle (the stock panels and the heat)
    inf = np.full((c.h, c.w), np.inf)
    unit = c.h / 720.0
    stock_flame = [[0.0, -70.0, 0.0, 9.0, 0.0, 10, 1.0, 0.75, 0.35, 0.9, 2.0]]   # the game's own small flame (a stand-in)

    def stock_room():
        img = np.ones((c.h, c.w, 3)) * np.array([0.16, 0.13, 0.10])
        for sx in (-8.0, 8.0):
            line(img, c, (sx, 0, 0), (sx, -62, 0), np.array([0.55, 0.50, 0.42]), 60)
        line(img, c, (-8, -62, 0), (8, -62, 0), np.array([0.55, 0.50, 0.42]), 20)
        raster_sprs(img, c, stock_flame, inf, unit)
        return img
    # None (stock)
    img = stock_room()
    im = Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8)).resize((W, H), Image.LANCZOS)
    caption(im, ['None / CRT / Vivid / Sepia / Old Film / Vignette:', "the game's own candle and medallion,",
                 'nothing added (the holy light is the spirit world\'s)'], 'tl')
    sheet.paste(im, (0, 0))
    # Thermal Vision: the cold world, her body hot (no medallion heat), the candle's flame hot with heat rising
    img = np.ones((c.h, c.w, 3)) * np.array([0.03, 0.06, 0.20])
    for i in range(-6, 7):
        line(img, c, (i * 60.0, 0, -400), (i * 60.0, 0, 400), np.array([0.05, 0.20, 0.40]), 240)
    for sx in (-8.0, 8.0):
        line(img, c, (sx, 0, 0), (sx, -62, 0), np.array([0.10, 0.35, 0.55]), 60)
    raster_tris(img, c, fh[len(fh) // 2]['T'], inf)
    im = Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8)).resize((W, H), Image.LANCZOS)
    caption(im, ['Thermal Vision: the candle\'s flame hot (white, yellow), heat', 'rising and wavering (HlCandleHeat, %d triangles);'
                 % len(fh[len(fh) // 2]['T']), 'walls hide it (depth-tested as the prints); no medallion heat'], 'tl')
    sheet.paste(im, (W + 6, 0))
    # Spirit Vision: the candle (frame 2 s) beside the ward (in the GIFs)
    im = frames_c[int(3.0 * fps)].copy()
    caption(im, ['Spirit Vision: the new looks (see the two GIFs)'], 'tl')
    sheet.paste(im, (0, H + 6))
    # Night Vision: the amplifier over the stock picture
    img = stock_room()
    lum = img @ np.array([0.30, 0.59, 0.11])
    img = np.stack([0.25 * lum, np.clip(1.6 * lum + 0.6 * lum ** 0.5 * (lum > 0.3), 0, 1), 0.25 * lum], -1)
    im = Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8)).resize((W, H), Image.LANCZOS)
    caption(im, ['Night Vision / Night Mono: the stock picture through', "the amplifier (it flares the candle's own flame);",
                 'nothing added'], 'tl')
    sheet.paste(im, (W + 6, H + 6))
    sheet.save(os.path.join(outdir, 'hl362_filters.png'))
    # a still sheet of the ward: calm, the breath's peak, repelling, low detail (the GIF's own frames)
    st = Image.new('RGB', (W * 2 + 6, H + 0), (40, 40, 40))
    st.paste(frames_m[int(1.2 * fps)], (0, 0))
    st.paste(frames_m[int(6.0 * fps)], (W + 6, 0))
    st.save(os.path.join(outdir, 'hl362_medallion_still.png'))
    st = Image.new('RGB', (W * 2 + 6, H + 0), (40, 40, 40))
    st.paste(frames_c[int(3.0 * fps)], (0, 0))
    st.paste(frames_g[int(3.0 * fps)], (W + 6, 0))
    st.save(os.path.join(outdir, 'hl362_candle_still.png'))
    print('wrote', outdir)


if __name__ == '__main__':
    main()
