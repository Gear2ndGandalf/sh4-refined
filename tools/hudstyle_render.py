# v3.86 U1: rasterises test\out\hudstyle_dump.exe's file the way Direct3D 8 draws it (pixel centres on whole numbers, top-left rule, gouraud,
# texture x diffuse, linear filter with linear mips, ONE / INVSRCALPHA, the grey shader's luma) and writes one PNG an image.
# Usage: py -3.10 hudstyle_render.py <dump.bin> <out dir> [stock preview .dds] [only names with this text]
import sys, os, struct
import numpy as np
from PIL import Image

def mips(a):
    out = [a]
    while out[-1].shape[0] > 4:
        p = out[-1]
        out.append((p[0::2, 0::2] + p[1::2, 0::2] + p[0::2, 1::2] + p[1::2, 1::2]) * 0.25)
    return out
def bilinear(t, u, v):
    n = t.shape[0]
    x, y = u * n - 0.5, v * n - 0.5
    xf, yf = np.floor(x), np.floor(y)
    fx, fy = (x - xf)[..., None], (y - yf)[..., None]
    x0, y0 = xf.astype(int), yf.astype(int)
    c = lambda i: np.clip(i, 0, n - 1)
    a = t[c(y0), c(x0)] * (1 - fx) + t[c(y0), c(x0 + 1)] * fx
    b = t[c(y0 + 1), c(x0)] * (1 - fx) + t[c(y0 + 1), c(x0 + 1)] * fx
    return a * (1 - fy) + b * fy
def draw(img, x, y, uv, col, tex, grey, clip, bias=0.0):
    area = (x[1] - x[0]) * (y[2] - y[0]) - (y[1] - y[0]) * (x[2] - x[0])
    if area == 0: return
    if area < 0:
        o = [0, 2, 1]
        x, y, uv, col, area = x[o], y[o], uv[o], col[o], -area
    x0, x1 = max(int(np.ceil(x.min())), clip[0]), min(int(np.floor(x.max())), clip[2] - 1)
    y0, y1 = max(int(np.ceil(y.min())), clip[1]), min(int(np.floor(y.max())), clip[3] - 1)
    if x1 < x0 or y1 < y0: return
    px, py = np.meshgrid(np.arange(x0, x1 + 1, dtype=np.float64), np.arange(y0, y1 + 1, dtype=np.float64))
    w, ins = [], None
    for i in range(3):
        a, b = (i + 1) % 3, (i + 2) % 3
        dx, dy = x[b] - x[a], y[b] - y[a]
        e = dx * (py - y[a]) - dy * (px - x[a])
        tl = dy < 0 or (dy == 0 and dx > 0)      # clockwise on a y-down screen: left edges go up, top edges go right
        k = (e >= 0) if tl else (e > 0)
        ins = k if ins is None else ins & k
        w.append(e / area)
    if not ins.any(): return
    w = [q[ins] for q in w]
    c = sum(w[i][:, None] * col[i] for i in range(3))
    if tex is not None:
        u, v = sum(w[i] * uv[i, 0] for i in range(3)), sum(w[i] * uv[i, 1] for i in range(3))
        n = tex[0].shape[0]
        d = np.linalg.solve(np.array([[x[1] - x[0], y[1] - y[0]], [x[2] - x[0], y[2] - y[0]]]), np.array([uv[1] - uv[0], uv[2] - uv[0]])) * n
        lod = np.log2(max(np.hypot(*d[0]), np.hypot(*d[1]), 1e-6)) + bias
        lod = min(max(lod, 0.0), len(tex) - 1.0)
        l0 = int(lod); f = lod - l0
        t = bilinear(tex[l0], u, v)
        if f > 0 and l0 + 1 < len(tex): t = t * (1 - f) + bilinear(tex[l0 + 1], u, v) * f
        if grey: t = np.concatenate([np.repeat((t[:, :3] @ np.array([0.299, 0.587, 0.114]))[:, None], 3, 1), t[:, 3:]], 1)
        c = c * t
    r = img[y0:y1 + 1, x0:x1 + 1]
    r[ins] = np.clip(c[:, :3] + r[ins] * (1 - c[:, 3:]), 0, 1)

def backdrop(pic, w, h, x0, x1, vision):
    """a dark game picture over the whole image, seen through a rough stand-in for the filter"""
    k = max((x1 - x0) / 640.0, h / 360.0)
    im = Image.fromarray(pic[:, 200:840]).resize((int(640 * k + 1), int(360 * k + 1)), Image.BICUBIC)
    a = np.asarray(im, np.float64)[:h, :x1 - x0] / 255.0 * 1.7
    g = a.mean(2, keepdims=True)
    if vision == 1: a = np.clip(np.concatenate([g * 0.35, g * 0.45, 0.20 + g * 1.3], 2), 0, 1)
    if vision == 2: a = g * np.array([0.75, 0.95, 1.15])
    if vision == 3: a = np.clip(g * 1.8, 0, 1) * np.array([0.30, 1.0, 0.40])
    if vision == 4: a = np.repeat(g * 1.8, 3, 2)
    if vision == 5: a = g * np.array([1.9, 1.75, 2.0])
    if vision == 6: a = np.array([0.95, 0.90, 0.80]) - np.clip(g * 1.4, 0, 0.75) * 0.6
    if vision == 7: a = np.concatenate([g * 2.4, g * 0.7, g * 0.7], 2)
    return np.clip(a, 0, 1)

def main():
    d = open(sys.argv[1], 'rb').read(); out = sys.argv[2]; only = sys.argv[4] if len(sys.argv) > 4 else ''
    pic = np.full((360, 1280, 3), 24, np.uint8)
    if len(sys.argv) > 3 and os.path.exists(sys.argv[3]):
        q = open(sys.argv[3], 'rb').read()
        pic = np.frombuffer(q[128:128 + 1280 * 360 * 4], np.uint8).reshape(360, 1280, 4)[..., [2, 1, 0]]
    assert d[:4] == b'HSTD'
    p = 4; atlas = {}; font = None
    I = lambda n=1: struct.unpack_from('<%di' % n, d, p)
    while d[p:p + 1] != b'E':
        t = d[p:p + 1]; p += 1
        if t == b'F':
            c = np.frombuffer(d, np.uint8, 1 << 20, p).reshape(1024, 1024, 1) / 255.0; p += 1 << 20
            font = mips(np.repeat(np.round(c * 15) / 15, 4, 2))      # A4R4G4B4
        elif t == b'A':
            s = I()[0]; p += 4
            a = np.frombuffer(d, np.uint8, 4 << 20, p).reshape(1024, 1024, 4)[..., [2, 1, 0, 3]] / 255.0; p += 4 << 20
            atlas[s] = mips(a)
            if not only or only == 'atlas':
                bg = np.where(((np.arange(1024)[:, None] // 16 + np.arange(1024)[None] // 16) & 1)[..., None], 0.20, 0.13)
                Image.fromarray((np.clip(a[..., :3] + bg * (1 - a[..., 3:]), 0, 1) * 255 + 0.5).astype(np.uint8)).save(os.path.join(out, 'atlas_%d.png' % s))
        elif t == b'I':
            name = d[p:p + 32].split(b'\0')[0].decode(); p += 32
            w, h, nb, back = I(4); p += 16
            img = np.zeros((h, w, 3)); skip = only and only not in name
            for _ in range(nb):
                style, vision, grey, x0, y0, x1, y1, ns, n = I(9); p += 36
                seg = [struct.unpack_from('<3i', d, p + 12 * i) for i in range(ns)]; p += 12 * ns
                v = np.frombuffer(d, np.float32, n * 7, p).reshape(n, 7).copy(); v[:, 4] = 0; v = v.astype(np.float64)
                c = np.frombuffer(d, np.uint32, n * 7, p).reshape(n, 7)[:, 4]; p += 28 * n
                if skip: continue
                img[y0:y1, x0:x1] = backdrop(pic, w, y1 - y0, x0, x1, vision)
                col = np.stack([c >> 16 & 255, c >> 8 & 255, c & 255, c >> 24], 1) / 255.0
                for i, (tex, first, sg) in enumerate(seg):
                    last = seg[i + 1][1] if i + 1 < ns else n
                    T = atlas[style] if tex == 0 else font
                    for k in range(first, last, 3):
                        uv = v[k:k + 3, 5:7]
                        plain = uv[0, 0] == uv[1, 0] == uv[2, 0] and uv[0, 1] == uv[1, 1] == uv[2, 1]
                        draw(img, v[k:k + 3, 0], v[k:k + 3, 1], uv, col[k:k + 3], None if plain else T, grey and tex == 0, (x0, y0, x1, y1))
            if not skip:
                Image.fromarray((img * 255 + 0.5).astype(np.uint8)).save(os.path.join(out, name + '.png')); print(name)
main()
