"""v3.61 GX361: a before / after preview of a haunting's heart under Spirit Vision (svveins.inc SvvCore, svheart_sim.h).

The heart's rings are the C code's own numbers: test\\out\\svheart_test.exe --dump look now beat gulp fd prints the corona
(layer 2, additive), the disc / fill (layer 3, premultiplied: colour, opacity; the filled look per angle row with its black
veins) and the rim light / beating glow (layer 4, BLENDOP MAX). This script rasterises them as svveins.inc's batch does
(24 segments, colours interpolated) over a stand-in of the ghost: Spirit Vision's black world with edge lines, the victim's
glowing body (SpiritGhost=Blood: a pale core ramping into crimson; White: a white glow), the bones' crimson aura and a few
tendrils (maroon / black with a crimson line) starting under the heart. The stand-ins are drawn here (no game art).

Usage (Git Bash, from the sandbox):  py -3.10 tools/heart_preview.py <abs path to test\\out\\svheart_test.exe> <outdir>
Writes <outdir>/heart_filled_sheet.png.
"""
import math
import os
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

SS = 2


def dump(exe, look, now, beat, gulp, fd=1.0):
    out = subprocess.run([exe, '--dump', str(look), '%.3f' % now, '%.3f' % beat, '%.3f' % gulp, '%.3f' % fd],
                         capture_output=True, text=True, check=True).stdout.split('\n')
    layers, i = {}, 0
    while i < len(out):
        w = out[i].split()
        i += 1
        if not w or w[0] != 'L':
            continue
        layer, k = int(w[1]), int(w[2])
        rows = int(w[3]) if len(w) > 3 else 1
        vals = []
        for _ in range(rows):
            ring = []
            for _ in range(k):
                ring.append([float(x) for x in out[i].split()])
                i += 1
            vals.append(ring)
        layers[layer] = vals
    return layers


def raster(img, pts, cols, alphas, mode):
    h, w, _ = img.shape
    xs, ys = [p[0] for p in pts], [p[1] for p in pts]
    x0, x1 = max(int(math.floor(min(xs))), 0), min(int(math.ceil(max(xs))), w - 1)
    y0, y1 = max(int(math.floor(min(ys))), 0), min(int(math.ceil(max(ys))), h - 1)
    if x0 > x1 or y0 > y1:
        return
    (ax, ay), (bx, by), (cx, cy) = pts
    den = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy)
    if abs(den) < 1e-9:
        return
    gx, gy = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
    l0 = ((by - cy) * (gx - cx) + (cx - bx) * (gy - cy)) / den
    l1 = ((cy - ay) * (gx - cx) + (ax - cx) * (gy - cy)) / den
    l2 = 1.0 - l0 - l1
    m = (l0 >= -1e-6) & (l1 >= -1e-6) & (l2 >= -1e-6)
    if not m.any():
        return
    c = l0[..., None] * cols[0] + l1[..., None] * cols[1] + l2[..., None] * cols[2]
    a = l0 * alphas[0] + l1 * alphas[1] + l2 * alphas[2]
    sub = img[y0:y1 + 1, x0:x1 + 1]
    if mode == 'add':
        sub[m] = np.minimum(sub[m] + c[m] * a[m][:, None], 1.0)
    elif mode == 'max':
        sub[m] = np.maximum(sub[m], np.minimum(c[m] * a[m][:, None], 1.0))
    else:  # premultiplied: src = colour x opacity, dst x (1 - opacity)
        sub[m] = sub[m] * (1.0 - a[m][:, None]) + c[m] * a[m][:, None]


def disc(img, cx, cy, R, rings, mode, per_angle=False):
    seg = 24
    for j in range(seg):
        a0, a1 = 2 * math.pi * j / seg, 2 * math.pi * (j + 1) / seg
        r0s = rings[j] if per_angle else rings[0]
        r1s = rings[(j + 1) % seg] if per_angle else rings[0]
        for m in range(1, len(r0s)):
            P, C, A = [], [], []
            for (rr, ang) in ((r0s[m - 1], a0), (r1s[m - 1], a1), (r1s[m], a1), (r0s[m], a0)):
                P.append((cx + R * rr[0] * math.cos(ang), cy + R * rr[0] * math.sin(ang)))
                C.append(np.array(rr[1:4], dtype=np.float32))
                A.append(rr[4])
            raster(img, [P[0], P[1], P[2]], [C[0], C[1], C[2]], [A[0], A[1], A[2]], mode)
            raster(img, [P[0], P[2], P[3]], [C[0], C[2], C[3]], [A[0], A[2], A[3]], mode)


def ghost(w, h, blood, seed=5):
    """Spirit Vision's black world with edge lines and the victim's glowing body (a stand-in)."""
    im = Image.new('RGB', (w, h), (0, 0, 0))
    d = ImageDraw.Draw(im)
    col = (60, 105, 170)
    d.line([(0, int(h * 0.86)), (w, int(h * 0.83))], fill=col, width=2 * SS)
    d.line([(int(w * 0.12), 0), (int(w * 0.10), int(h * 0.85))], fill=col, width=2 * SS)
    d.rectangle([int(w * 0.62), int(h * 0.15), int(w * 0.90), int(h * 0.83)], outline=col, width=SS)
    img = np.asarray(im, dtype=np.float32) / 255.0
    gx, gy = np.meshgrid(np.arange(w), np.arange(h))
    body = np.zeros((h, w), dtype=np.float32)
    parts = [(0.5, 0.20, 0.055, 0.07), (0.5, 0.40, 0.11, 0.16), (0.5, 0.62, 0.09, 0.10), (0.40, 0.42, 0.03, 0.15),
             (0.60, 0.42, 0.03, 0.15), (0.45, 0.78, 0.035, 0.14), (0.55, 0.78, 0.035, 0.14)]
    for (px, py, rx, ry) in parts:
        dd = ((gx / w - px) / rx) ** 2 + ((gy / h - py) / ry) ** 2
        body = np.maximum(body, np.exp(-dd * 2.2))
    if blood:
        pale, deep = np.array([1.0, 0.86, 0.84]), np.array([0.42, 0.02, 0.06])
        t = np.clip(body * 1.2, 0, 1)[..., None]
        glow = (deep + (pale - deep) * t ** 1.5) * np.clip(body * 1.4, 0, 1)[..., None] * 0.85
        aura = np.exp(-((gx / w - 0.5) / 0.20) ** 2 - ((gy / h - 0.48) / 0.36) ** 2)[..., None] * np.array([0.30, 0.012, 0.035]) * 0.9
        img = np.minimum(img + aura, 1.0)
    else:
        glow = np.array([0.90, 0.97, 1.00]) * np.clip(body * 1.3, 0, 1)[..., None] * 0.80
    return np.minimum(img + glow, 1.0).astype(np.float32)


def tendrils(img, cx, cy, R, n=5, seed=3):
    rng = np.random.default_rng(seed)
    h, w, _ = img.shape
    for i in range(n):
        ang = 2 * math.pi * (i + 0.4 * rng.random()) / n
        pts = []
        for k in range(24):
            t = k / 23
            a = ang + 0.5 * math.sin(3 * t + i)
            r = R * (0.45 + 6.5 * t)
            pts.append((cx + r * math.cos(a), cy + r * math.sin(a) + 40 * SS * t * t))
        for k in range(1, len(pts)):
            t = k / 23
            wd = (7.0 - 5.5 * t) * SS
            for (wmul, colr, mode) in ((2.6, (0.30, 0.012, 0.035), 'add'), (1.0, (0.035, 0.002, 0.012), 'pre'),
                                       (0.25, (1.0, 0.05, 0.06), 'max')):
                (x0, y0), (x1, y1) = pts[k - 1], pts[k]
                dx, dy = x1 - x0, y1 - y0
                ln = math.hypot(dx, dy) or 1
                nx, ny = -dy / ln * wd * wmul, dx / ln * wd * wmul
                quad = [(x0 + nx, y0 + ny), (x1 + nx, y1 + ny), (x1 - nx, y1 - ny), (x0 - nx, y0 - ny)]
                c = np.array(colr, dtype=np.float32)
                a = 0.9 if mode == 'pre' else 0.6
                raster(img, [quad[0], quad[1], quad[2]], [c, c, c], [a, a, a], mode)
                raster(img, [quad[0], quad[2], quad[3]], [c, c, c], [a, a, a], mode)


def heart(exe, look, now, beat, gulp, blood=True):
    W = H = 420 * SS
    img = ghost(W, H, blood)
    cx, cy, R = W * 0.5, H * 0.36, 44.0 * SS
    tendrils(img, cx, cy, R)
    L = dump(exe, look, now, beat, gulp)
    disc(img, cx, cy, R, L[2], 'add')
    disc(img, cx, cy, R, L[3], 'pre', per_angle=len(L[3]) > 1)
    disc(img, cx, cy, R, L[4], 'max')
    im = Image.fromarray((np.clip(img, 0, 1) * 255 + 0.5).astype(np.uint8), 'RGB')
    return im.resize((W // SS, H // SS), Image.LANCZOS)


def label(im, text, sub):
    d = ImageDraw.Draw(im)
    try:
        f, f2 = ImageFont.truetype('segoeui.ttf', 16), ImageFont.truetype('segoeui.ttf', 12)
    except OSError:
        f = f2 = ImageFont.load_default()
    d.text((8, 6), text, fill=(235, 235, 235), font=f)
    d.text((8, 27), sub, fill=(170, 180, 200), font=f2)
    return im


def main():
    exe, out = sys.argv[1], sys.argv[2]
    os.makedirs(out, exist_ok=True)
    panels = [
        label(heart(exe, 0, 10.0, 0.0, 0.0), 'v3.60: between beats', 'a black hole in the red aura, a crimson rim ring'),
        label(heart(exe, 0, 10.0, 1.0, 0.0), 'v3.60: a beat', 'the ring flares; the middle stays a hole'),
        label(heart(exe, 0, 10.0, 0.0, 0.0, blood=False), 'v3.60: SpiritGhost=White', 'the same hollow heart'),
        label(heart(exe, 1, 10.0, 0.0, 0.0), 'v3.61: between beats', 'filled: dark crimson, black veins, no ring'),
        label(heart(exe, 1, 10.4, 1.0, 0.6), 'v3.61: a beat and a gulp', 'the middle glows with the heartbeat'),
        label(heart(exe, 1, 10.0, 0.0, 0.0, blood=False), 'v3.61: SpiritGhost=White', 'filled the same way'),
    ]
    pw, ph = panels[0].size
    sheet = Image.new('RGB', (pw * 3, ph * 2 + 36), (18, 18, 22))
    for i, p in enumerate(panels):
        sheet.paste(p, ((i % 3) * pw, 36 + (i // 3) * ph))
    d = ImageDraw.Draw(sheet)
    try:
        f = ImageFont.truetype('segoeui.ttf', 17)
    except OSError:
        f = ImageFont.load_default()
    d.text((10, 8), "SH4 Refined v3.61 GX361: a victim's heart in Spirit Vision, before / after (the C code's rings; the ghost "
                    "and tendrils are stand-ins). SpiritHeartFill=0 = v3.60", fill=(230, 230, 230), font=f)
    sheet.save(os.path.join(out, 'heart_filled_sheet.png'))
    print('wrote', os.path.join(out, 'heart_filled_sheet.png'))


if __name__ == '__main__':
    main()
